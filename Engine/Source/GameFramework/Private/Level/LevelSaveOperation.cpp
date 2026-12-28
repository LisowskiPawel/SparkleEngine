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
	const bool bWriteLevelDocument = bSourceWorkspace && Paths::IsUnderRoot(path, project / "Levels");
	return bWriteLevelDocument;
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
	const bool bCanWriteLevelDocument = CanWriteLevelDocument(m_description.SourcePath);
	if (!bCanWriteLevelDocument)
	{
		throw Diagnostics::Error("Level saving requires a source project document.");
	}

	LevelParsing::ValidateSkyTexture(m_description.Sky);

	// The cooked scene stays locked until the document that refers to it is written.
	std::optional<Files::DirectoryReadLock> files;
	const bool bSceneAssetEmpty = m_description.SceneAsset.empty();
	if (!bSceneAssetEmpty)
	{
		const auto cookedAssetRootPath = Filesystem::GetCookedAssetRootPath();
		files.emplace(cookedAssetRootPath);
		const SceneDesc scene = LoadSceneDescription(*files, m_description.SceneAsset);
		KeepChangedSceneObjects(m_description, scene);
	}

	SerializeAndReplace();
}

static void ReplaceLevelDocument(const std::filesystem::path& path, std::string_view text)
{
	const std::filesystem::path lockPath = Files::BuildTemporaryPath(path, ".save-lock");
	auto* const lockPathText = lockPath.c_str();
	const HANDLE file = CreateFileW(lockPathText, GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
	const bool bMissingFile = file == INVALID_HANDLE_VALUE;
	if (bMissingFile)
	{
		throw Diagnostics::Error("Could not acquire the source document for saving.");
	}

	const std::unique_ptr<void, decltype(&CloseHandle)> lock(file, &CloseHandle);
	const std::filesystem::path temporaryPath = Files::BuildTemporaryPath(path);
	Files::CleanupTemporaryFile(temporaryPath);

	try
	{
		Files::WriteFileBytes(temporaryPath, std::as_bytes(std::span(text)), FileWriteMode::CreateDurable);
		auto* const pathText = path.c_str();
		auto* const temporaryPathText = temporaryPath.c_str();
		const bool bReplaceFileW = ReplaceFileW(pathText, temporaryPathText, nullptr, 0, nullptr, nullptr);
		if (!bReplaceFileW)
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
	const std::filesystem::path path = m_description.SourcePath;
	const std::string text = LevelParsing::WriteLevelDescription(m_description);
	LevelDesc accepted = LevelParsing::ReadLevelDescription(text, path);

	ReplaceLevelDocument(path, text);
	m_description = std::move(accepted);
}

void LevelSaveOperation::Accept(LevelDesc& level)
{
	const bool bHasFailure = static_cast<bool>(m_failure);
	if (bHasFailure)
	{
		std::rethrow_exception(m_failure);
	}

	level = std::move(m_description);
}
