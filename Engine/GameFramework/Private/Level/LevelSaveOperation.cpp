#include "PCH.h"
#include "Level/LevelSaveOperation.h"

#include "GameFramework/Public/Assets/Cooked/CookedSceneManifest.h"
#include "Assets/Loaders/CookedAssetFileSet.h"
#include "Assets/Loading/SceneAssetFileReader.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Files/FileSetPublication.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Level/LevelAsset.h"
#include "Level/Loading/SceneObjectOverrides.h"
#include "Level/Parsing/LevelDocumentFormat.h"
#include "Level/Parsing/SkySectionParser.h"

#include <TaskScheduler_c.h>
#include <locale>
#include <new>
#include <sstream>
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
    m_path(level.GetSourcePath()),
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

void LevelSaveOperation::Wait() noexcept
{
	if (m_task)
	{
		enkiWaitForPinnedTask(m_io, m_task);
	}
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
	if (!HasLevelAuthoringWorkspace() || !Paths::IsUnderRoot(m_path, project) || !Paths::IsUnderRoot(m_path, project / "Levels"))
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
	const auto manifest = Assets::SceneAssetFileReader::ReadManifest(m_description.sceneAsset, files);
	Assets::ValidateSceneCamera(m_description.sceneCamera, manifest);
	Assets::KeepChangedSceneObjects(m_description, manifest);
	SerializeAndPublish();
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
	std::istringstream input(std::move(output).str());
	LevelDesc accepted = LevelParsing::ReadLevelDescription(input, m_path);

	std::string error;
	if (!Files::TryReplaceTextAtomic(m_path, input.view(), m_stop.get_token(), error))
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
	level.AcceptSavedDocument(std::move(m_description));
}
