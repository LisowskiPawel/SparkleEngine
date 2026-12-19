#include "PCH.h"
#include "Level/LevelSaveOperation.h"

#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Publication/CookedAssetFileSet.h"
#include "Assets/Loaders/SceneManifestLoader.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Level/LevelAsset.h"
#include "Level/Loading/SceneObjectOverrides.h"
#include "Assets/Public/Level/LevelDocument.h"

#include <TaskScheduler_c.h>
#include <locale>
#include <new>
#include <sstream>
#include <memory>

#include <Windows.h>
#include <system_error>
#include <utility>

bool HasLevelAuthoringWorkspace()
{
	constexpr bool bAuthoringProfile = SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING;
	if (!bAuthoringProfile)
	{
		return false;
	}
	const auto& workspace = Filesystem::GetWorkspaceRootPath();
	std::error_code error;
	return std::filesystem::is_regular_file(workspace / "CMakeLists.txt", error) && Paths::IsUnderRoot(Filesystem::GetProjectPath(), workspace / "Projects");
}

LevelSaveOperation::LevelSaveOperation(const LevelAsset& level, LevelDesc description, enkiTaskScheduler* io, std::stop_token parentStop) :
    m_description(std::move(description)),
    m_path(level.SourcePath),
    m_io(io),
    m_parentStop(parentStop)
{
	if (m_io)
	{
		const auto config = enkiGetTaskSchedulerConfig(m_io);
		if (config.numTaskThreadsToCreate == 0)
		{
			throw Diagnostics::Error("Level saving needs a native I/O worker.");
		}
		m_task = enkiCreatePinnedTask(m_io, Run, config.numExternalTaskThreads + config.numTaskThreadsToCreate);
		if (!m_task)
		{
			throw std::bad_alloc();
		}
		enkiSetArgsPinnedTask(m_task, this);
	}
}

LevelSaveOperation::~LevelSaveOperation() noexcept
{
	if (m_task)
	{
		Cancel();
		enkiWaitForPinnedTask(m_io, m_task);
		enkiDeletePinnedTask(m_io, m_task);
	}
}

void LevelSaveOperation::Submit() noexcept
{
	if (m_task)
	{
		enkiAddPinnedTask(m_io, m_task);
	}
	else
	{
		Run(this);
	}
}

bool LevelSaveOperation::IsSettled() const noexcept
{
	return !m_task || enkiIsPinnedTaskComplete(m_io, m_task);
}

void LevelSaveOperation::Cancel() noexcept
{
	m_stop.request_stop();
}

void LevelSaveOperation::Run(void* argument) noexcept
{
	auto& save = *static_cast<LevelSaveOperation*>(argument);
	try
	{
		save.WriteSourceDocument();
	}
	catch (...)
	{
		save.m_failure = std::current_exception();
	}
}

void LevelSaveOperation::WriteSourceDocument()
{
	const std::stop_callback stopWithHost(m_parentStop, [this] { m_stop.request_stop(); });
	if (m_stop.stop_requested())
	{
		throw Diagnostics::Error("Level save cancelled before publication.");
	}
	const auto& project = Filesystem::GetProjectPath();
	const bool bAuthoringWorkspace = HasLevelAuthoringWorkspace();
	const bool bProjectPath = bAuthoringWorkspace && Paths::IsUnderRoot(m_path, project);
	const bool bLevelPath = bProjectPath && Paths::IsUnderRoot(m_path, project / "Levels");
	if (!bLevelPath)
	{
		throw Diagnostics::Error("Level saving requires a source project document.");
	}
	LevelParsing::ValidateSkyTexture(m_description.sky);
	if (m_description.sceneAsset.empty())
	{
		SerializeAndPublish();
		return;
	}

	const Files::FileSetReadScope publication(Filesystem::GetCookedAssetRootPath());
	Assets::CookedAssetAllocationBudget budget;
	Assets::CookedAssetFileSet files(publication, budget, m_stop.get_token());
	const auto manifest = Assets::SceneManifestLoader::Read(m_description.sceneAsset, files);
	Assets::ValidateSceneCamera(m_description.sceneCamera, manifest);
	Assets::KeepChangedSceneObjects(m_description, manifest);
	SerializeAndPublish();
}

static bool TryPublishLevelDocument(const std::filesystem::path& path, std::string_view text, std::stop_token cancellation, std::string& outErrorMessage)
{
	const auto lockPath = Files::BuildTemporaryPath(path, ".save-lock");
	const HANDLE file = CreateFileW(lockPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
	if (file == INVALID_HANDLE_VALUE)
	{
		outErrorMessage = "Could not acquire the source document for saving.";
		return false;
	}
	const std::unique_ptr<void, decltype(&CloseHandle)> lock(file, &CloseHandle);
	const auto temporaryPath = Files::BuildTemporaryPath(path);
	Files::CleanupTemporaryFile(temporaryPath);
	const auto bytes = std::as_bytes(std::span(text));
	const bool bWritten = Files::TryWriteNewFileDurable(temporaryPath, bytes, outErrorMessage);
	const bool bCanceled = cancellation.stop_requested();
	if (bWritten && bCanceled)
	{
		outErrorMessage = "Document save cancelled before publication.";
	}
	else if (bWritten)
	{
		if (ReplaceFileW(path.c_str(), temporaryPath.c_str(), nullptr, 0, nullptr, nullptr))
		{
			return true;
		}
		outErrorMessage = "Could not replace the source document.";
	}
	Files::CleanupTemporaryFile(temporaryPath);
	return false;
}

void LevelSaveOperation::SerializeAndPublish()
{
	std::ostringstream output;
	output.imbue(std::locale::classic());
	LevelParsing::WriteLevelDescription(output, m_description);
	if (!output)
	{
		throw Diagnostics::Error("Could not serialize the level document.");
	}
	const auto text = output.view();
	LevelDesc accepted = LevelParsing::ReadLevelDescription(text, m_path);

	std::string error;
	if (!TryPublishLevelDocument(m_path, text, m_stop.get_token(), error))
	{
		throw Diagnostics::Error(error);
	}
	m_description = std::move(accepted);
}

void LevelSaveOperation::Accept(LevelAsset& level)
{
	if (m_failure)
	{
		std::rethrow_exception(m_failure);
	}
	level.Description = std::move(m_description);
}
