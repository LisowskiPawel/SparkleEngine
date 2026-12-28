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
		return part == L"." || part == L"..";
	};
	return bRelativeName && std::ranges::none_of(path, isTraversal);
}

namespace Filesystem
{
	std::filesystem::path GetCookedShaderRootPath()
	{
		return GetCookedAssetRootPath() / "Shaders";
	}

	std::filesystem::path GetCookedShaderSymbolsRootPath()
	{
		return GetCookedAssetRootPath() / "ShaderSymbols";
	}

	std::filesystem::path GetCookedTextureRootPath()
	{
		return GetCookedAssetRootPath() / "Textures";
	}

	bool IsCookedTextureReference(const std::filesystem::path& reference)
	{
		return Paths::GetLowercaseExtension(reference) == L".stex" && IsRelativeAssetPath(reference);
	}

	std::optional<std::filesystem::path> ResolveCookedTexturePath(const std::filesystem::path& reference)
	{
		if (!IsCookedTextureReference(reference))
		{
			return std::nullopt;
		}

		const std::filesystem::path textureRoot = GetCookedTextureRootPath();
		for (const std::filesystem::path& root : {textureRoot, GetCookedAssetRootPath()})
		{
			const std::filesystem::path path = root / reference;
			std::error_code error;
			const bool bExists = std::filesystem::is_regular_file(path, error);
			if (bExists && Paths::IsUnderRoot(path, textureRoot))
			{
				return Paths::Normalize(path);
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
		return bPlainName && IsRelativeAssetPath(path);
	}

	std::filesystem::path CookedSceneAsset(const std::filesystem::path& sceneAsset, const std::filesystem::path& cookedRoot)
	{
		const std::filesystem::path root = cookedRoot / "SceneManifests";
		std::filesystem::path path = root / sceneAsset;
		path += ".sscn";
		if (!IsSceneAssetName(sceneAsset) || !IsUnderRoot(path, root))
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
		return cookedRoot / directory / (Formatting::FormatHexUInt64(id) + extension);
	}
}
