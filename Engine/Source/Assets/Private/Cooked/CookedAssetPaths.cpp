// Names where cooked content lives on disk: the cooked root, its folders and the file of each asset.

#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <array>
#include <system_error>
#include <utility>

static bool IsRelativeAssetPath(const std::filesystem::path& path)
{
	const bool bRelativeName = path.has_filename() && !path.has_root_path();
	const auto isTraversal = [](const auto& part)
	{
		const bool bMatches = part == L"." || part == L"..";
		return bMatches;
	};
	const bool bRelativeAssetPath = bRelativeName && std::ranges::none_of(path, isTraversal);
	return bRelativeAssetPath;
}

namespace Filesystem
{
	std::filesystem::path GetCookedShaderRootPath()
	{
		const auto cookedShaderRootPath = GetCookedAssetRootPath() / "Shaders";
		return cookedShaderRootPath;
	}

	std::filesystem::path GetCookedShaderSymbolsRootPath()
	{
		const auto cookedShaderSymbolsRootPath = GetCookedAssetRootPath() / "ShaderSymbols";
		return cookedShaderSymbolsRootPath;
	}

	std::filesystem::path GetCookedTextureRootPath()
	{
		const auto cookedTextureRootPath = GetCookedAssetRootPath() / "Textures";
		return cookedTextureRootPath;
	}

	bool IsCookedTextureReference(const std::filesystem::path& reference)
	{
		const bool bCookedTextureReference = Paths::GetLowercaseExtension(reference) == L".stex" && IsRelativeAssetPath(reference);
		return bCookedTextureReference;
	}

	std::optional<std::filesystem::path> ResolveCookedTexturePath(const std::filesystem::path& reference)
	{
		const bool bIsCookedTextureReference = IsCookedTextureReference(reference);
		if (!bIsCookedTextureReference)
		{
			return std::nullopt;
		}

		const std::filesystem::path textureRoot = GetCookedTextureRootPath();
		for (const std::filesystem::path& root : {textureRoot, GetCookedAssetRootPath()})
		{
			const std::filesystem::path path = root / reference;
			std::error_code error;
			const bool bExists = std::filesystem::is_regular_file(path, error);
			const bool bExistingTexture = bExists && Paths::IsUnderRoot(path, textureRoot);
			if (bExistingTexture)
			{
				auto cookedTexturePath = Paths::Normalize(path);
				return cookedTexturePath;
			}
		}

		return std::nullopt;
	}
}

namespace Paths
{
	bool IsSceneAssetName(const std::filesystem::path& path)
	{
		const bool bContainsFieldDelimiter = path.native().find_first_of(L"|:\r\n") != std::wstring::npos;
		const bool bPlainName = !path.has_extension() && !bContainsFieldDelimiter;
		const bool bSceneAssetName = bPlainName && IsRelativeAssetPath(path);
		return bSceneAssetName;
	}

	std::filesystem::path CookedSceneAsset(const std::filesystem::path& sceneAsset, const std::filesystem::path& cookedRoot)
	{
		const std::filesystem::path root = cookedRoot / "SceneManifests";
		std::filesystem::path path = root / sceneAsset;
		path += ".sscn";
		const bool bInvalidScenePath = !IsSceneAssetName(sceneAsset) || !IsUnderRoot(path, root);
		if (bInvalidScenePath)
		{
			throw Diagnostics::Error("Invalid scene asset name: " + sceneAsset.generic_string());
		}

		return path;
	}

	std::filesystem::path CookedResource(CookedResourceKind kind, std::uint64_t id, const std::filesystem::path& cookedRoot)
	{
		static constexpr std::array layouts{
			std::pair{"Meshes", ".smsh"},
			std::pair{"Materials", ".smat"},
			std::pair{"Skeletons", ".sskel"},
			std::pair{"Animations", ".sanim"},
		};
		const auto [directory, extension] = layouts[static_cast<std::size_t>(kind)];
		const auto cookedResource = cookedRoot / directory / (Formatting::FormatHexUInt64(id) + extension);
		return cookedResource;
	}
}
