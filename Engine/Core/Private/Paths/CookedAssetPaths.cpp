#include "PCH.h"

#include "Core/Public/Paths/CookedAssetPaths.h"

#include "FileSystemPathState.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>

namespace Filesystem
{
	std::filesystem::path ShowcaseCookedDirectory(const std::filesystem::path& productRoot)
	{
		return ShowcaseDirectory(productRoot) / "Cooked";
	}

	const std::filesystem::path& GetCookedAssetRootPath()
	{
		return GetFileSystemPathState().cookedAssetRootPath;
	}

	const std::filesystem::path& GetCookedShaderRootPath()
	{
		return GetFileSystemPathState().cookedShaderRootPath;
	}

	const std::filesystem::path& GetGlobalShaderMapPath()
	{
		return GetFileSystemPathState().globalShaderMapPath;
	}

	const std::filesystem::path& GetCookedShaderLibraryPath()
	{
		return GetFileSystemPathState().cookedShaderLibraryPath;
	}

	const std::filesystem::path& GetCookedTextureRootPath()
	{
		return GetFileSystemPathState().cookedTextureRootPath;
	}

	std::filesystem::path BuildGlobalShaderMapPath(const std::filesystem::path& cookedShaderRootPath)
	{
		return Paths::Normalize(cookedShaderRootPath / "GlobalShaderMap.smap");
	}

	std::filesystem::path BuildCookedShaderLibraryPath(const std::filesystem::path& cookedShaderRootPath)
	{
		return Paths::Normalize(cookedShaderRootPath / "CookedShaderLibrary.slib");
	}
}

namespace Paths
{
	bool IsSceneAssetName(const std::filesystem::path& path)
	{
		const bool bHasFilename = path.has_filename();
		const bool bHasRoot = path.has_root_path();
		const bool bRelativeName = bHasFilename && !bHasRoot;
		const bool bHasExtension = path.has_extension();
		if (!bRelativeName || bHasExtension)
		{
			return false;
		}
		const bool bContainsFieldDelimiter = path.native().find_first_of(L"|:\r\n") != std::wstring::npos;
		return !bContainsFieldDelimiter && std::ranges::none_of(path, [](const auto& part) { return part == L"." || part == L".."; });
	}

	std::filesystem::path CookedSceneAsset(const std::filesystem::path& sceneAsset)
	{
		const auto root = Filesystem::GetCookedAssetRootPath() / "SceneManifests";
		auto path = root / sceneAsset;
		path += ".sscn";
		const bool bValidName = IsSceneAssetName(sceneAsset);
		const bool bContained = bValidName && IsUnderRoot(path, root);
		if (!bContained)
		{
			throw Diagnostics::Error("Invalid scene asset name: " + sceneAsset.generic_string());
		}
		return path;
	}

	std::filesystem::path CookedMeshAsset(std::uint64_t meshAssetId)
	{
		return Filesystem::GetCookedAssetRootPath() / "Meshes" / (Formatting::FormatHexUInt64(meshAssetId) + ".smsh");
	}

	std::filesystem::path CookedMaterialAsset(std::uint64_t materialAssetId)
	{
		return Filesystem::GetCookedAssetRootPath() / "Materials" / (Formatting::FormatHexUInt64(materialAssetId) + ".smat");
	}

	std::filesystem::path CookedSkeletonAsset(std::uint64_t skeletonAssetId)
	{
		return Filesystem::GetCookedAssetRootPath() / "Skeletons" / (Formatting::FormatHexUInt64(skeletonAssetId) + ".sskel");
	}

	std::filesystem::path CookedAnimationAsset(std::uint64_t animationAssetId)
	{
		return Filesystem::GetCookedAssetRootPath() / "Animations" / (Formatting::FormatHexUInt64(animationAssetId) + ".sanim");
	}
}
