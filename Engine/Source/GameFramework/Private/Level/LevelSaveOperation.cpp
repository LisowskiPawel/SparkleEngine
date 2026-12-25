// Saves one level to disk without blocking the frame.

#include "PCH.h"
#include "Level/LevelSaveOperation.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Level/LevelSceneOverrides.h"
#include "SceneLoading/SceneResourceLoader.h"

#include <optional>
#include <span>

#include <memory>

#include <Windows.h>
#include <system_error>
#include <utility>

bool CanWriteLevelDocument(const std::filesystem::path& path)
{
	constexpr bool bAuthoringProfile = SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING;
	if (!bAuthoringProfile)
	{
		return false;
	}
	const auto& workspace = Filesystem::GetWorkspaceRootPath();
	std::error_code error;
	const auto& project = Filesystem::GetProjectPath();
	const bool bSourceWorkspace = std::filesystem::is_regular_file(workspace / "CMakeLists.txt", error) && Paths::IsUnderRoot(project, workspace / "Projects");
	return bSourceWorkspace && Paths::IsUnderRoot(path, project / "Levels");
}

LevelSaveOperation::LevelSaveOperation(LevelDesc description, enki::TaskScheduler* io) :
    m_description(std::move(description)),
    m_io(io)
{
	if (m_io)
	{
		const auto config = m_io->GetConfig();
		if (config.numTaskThreadsToCreate == 0)
		{
			throw Diagnostics::Error("Level saving needs a native I/O worker.");
		}
		threadNum = config.numExternalTaskThreads + config.numTaskThreadsToCreate;
	}
}

LevelSaveOperation::~LevelSaveOperation() noexcept
{
	if (m_io)
	{
		Cancel();
		m_io->WaitforTask(this);
	}
}

void LevelSaveOperation::Submit() noexcept
{
	if (m_io)
	{
		m_io->AddPinnedTask(this);
	}
	else
	{
		Execute();
	}
}

void LevelSaveOperation::Execute() noexcept
{
	try
	{
		WriteSourceDocument();
	}
	catch (...)
	{
		m_failure = std::current_exception();
	}
}

void LevelSaveOperation::WriteSourceDocument()
{
	if (m_stop.stop_requested())
	{
		throw Diagnostics::Error("Level save cancelled before the document was written.");
	}
	if (!CanWriteLevelDocument(m_description.sourcePath))
	{
		throw Diagnostics::Error("Level saving requires a source project document.");
	}
	LevelParsing::ValidateSkyTexture(m_description.sky);
	// The cooked scene stays locked until the document that refers to it is written.
	std::optional<Files::DirectoryReadLock> files;
	if (!m_description.sceneAsset.empty())
	{
		files.emplace(Filesystem::GetCookedAssetRootPath(), m_stop.get_token());
		Assets::AssetLoadBudget budget;
		const auto scene = LoadSceneDescription(*files, m_description.sceneAsset, budget);
		ValidateSceneCamera(m_description, scene);
		KeepChangedSceneObjects(m_description, scene);
	}
	SerializeAndReplace();
}

static void ReplaceLevelDocument(const std::filesystem::path& path, std::string_view text, std::stop_token cancellation)
{
	const auto lockPath = Files::BuildTemporaryPath(path, ".save-lock");
	const HANDLE file = CreateFileW(lockPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
	if (file == INVALID_HANDLE_VALUE)
	{
		throw Diagnostics::Error("Could not acquire the source document for saving.");
	}
	const std::unique_ptr<void, decltype(&CloseHandle)> lock(file, &CloseHandle);
	const auto temporaryPath = Files::BuildTemporaryPath(path);
	Files::CleanupTemporaryFile(temporaryPath);
	try
	{
		Files::WriteFileBytes(temporaryPath, std::as_bytes(std::span(text)), Files::FileWriteMode::CreateDurable);
		if (cancellation.stop_requested())
		{
			throw Diagnostics::Error("Document save cancelled before the document was replaced.");
		}
		if (!ReplaceFileW(path.c_str(), temporaryPath.c_str(), nullptr, 0, nullptr, nullptr))
		{
			throw Diagnostics::Error("Could not replace the source document.");
		}
	}
	catch (...)
	{
		Files::CleanupTemporaryFile(temporaryPath);
		throw;
	}
}

void LevelSaveOperation::SerializeAndReplace()
{
	const auto path = m_description.sourcePath;
	const auto text = LevelParsing::WriteLevelDescription(m_description);
	LevelDesc accepted = LevelParsing::ReadLevelDescription(text, path);

	ReplaceLevelDocument(path, text, m_stop.get_token());
	m_description = std::move(accepted);
}

void LevelSaveOperation::Accept(LevelDesc& level)
{
	if (m_failure)
	{
		std::rethrow_exception(m_failure);
	}
	level = std::move(m_description);
}
