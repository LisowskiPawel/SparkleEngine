// Saves one level to disk without blocking the frame.

#include "Level/LevelSaveOperation.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Level/LevelSceneOverrides.h"
#include "SceneLoading/LoadedScene.h"

#include <Windows.h>

#include <memory>
#include <optional>
#include <span>
#include <system_error>
#include <utility>

using Files::FileWriteMode;

bool CanWriteLevelDocument(const std::filesystem::path& path)
{
	constexpr bool bAuthoringProfile = SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING;
	if (!bAuthoringProfile)
	{
		return false;
	}
	const std::filesystem::path& workspace = Filesystem::GetWorkspaceRootPath();
	std::error_code error;
	const std::filesystem::path& project = Filesystem::GetProjectPath();
	const bool bSourceWorkspace = std::filesystem::is_regular_file(workspace / "CMakeLists.txt", error) && Paths::IsUnderRoot(project, workspace / "Projects");
	return bSourceWorkspace && Paths::IsUnderRoot(path, project / "Levels");
}

LevelSaveOperation::LevelSaveOperation(LevelDesc description, enki::TaskScheduler* ioLane) :
	m_description(std::move(description)),
	m_task(ioLane, [this] { Save(); })
{
}

void LevelSaveOperation::Save() noexcept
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
	if (!CanWriteLevelDocument(m_description.sourcePath))
	{
		throw Diagnostics::Error("Level saving requires a source project document.");
	}
	LevelParsing::ValidateSkyTexture(m_description.sky);
	// The cooked scene stays locked until the document that refers to it is written.
	std::optional<Files::DirectoryReadLock> files;
	if (!m_description.sceneAsset.empty())
	{
		files.emplace(Filesystem::GetCookedAssetRootPath());
		const SceneDesc scene = LoadSceneDescription(*files, m_description.sceneAsset);
		KeepChangedSceneObjects(m_description, scene);
	}
	SerializeAndReplace();
}

static void ReplaceLevelDocument(const std::filesystem::path& path, std::string_view text)
{
	const std::filesystem::path lockPath = Files::BuildTemporaryPath(path, ".save-lock");
	const HANDLE file = CreateFileW(lockPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
	if (file == INVALID_HANDLE_VALUE)
	{
		throw Diagnostics::Error("Could not acquire the source document for saving.");
	}
	const std::unique_ptr<void, decltype(&CloseHandle)> lock(file, &CloseHandle);
	const std::filesystem::path temporaryPath = Files::BuildTemporaryPath(path);
	Files::CleanupTemporaryFile(temporaryPath);
	try
	{
		Files::WriteFileBytes(temporaryPath, std::as_bytes(std::span(text)), FileWriteMode::CreateDurable);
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
	const std::filesystem::path path = m_description.sourcePath;
	const std::string text = LevelParsing::WriteLevelDescription(m_description);
	LevelDesc accepted = LevelParsing::ReadLevelDescription(text, path);

	ReplaceLevelDocument(path, text);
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
