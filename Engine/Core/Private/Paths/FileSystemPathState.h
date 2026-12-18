#pragma once

#include <filesystem>

namespace Filesystem
{
	struct FileSystemPathState final
	{
		std::filesystem::path workspacePath;
		std::filesystem::path cookedAssetRootPath;
		std::filesystem::path cookedShaderRootPath;
		std::filesystem::path globalShaderMapPath;
		std::filesystem::path cookedShaderLibraryPath;
		std::filesystem::path cookedTextureRootPath;
		std::filesystem::path projectPath;
		std::filesystem::path enginePath;
	};

	const FileSystemPathState& GetFileSystemPathState(const std::filesystem::path& workspaceRoot = {}, const std::filesystem::path& projectRoot = {}, const std::filesystem::path& cookedRoot = {});
}
