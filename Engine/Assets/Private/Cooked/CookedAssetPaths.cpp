#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <array>
#include <system_error>
#include <utility>

namespace Paths
{
	static bool IsRelativeAssetPath(const std::filesystem::path& path)
	{
		const bool bHasFilename = path.has_filename();
		const bool bRelative = !path.has_root_path();
		const bool bHasRelativeName = bHasFilename && bRelative;
		return bHasRelativeName && std::ranges::none_of(path, [](const auto& part) { return part == L"." || part == L".."; });
	}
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

	std::filesystem::path GetGlobalShaderMapPath(const std::filesystem::path& cookedShaderRootPath)
	{
		return Paths::Normalize(cookedShaderRootPath / "GlobalShaderMap.smap");
	}

	std::filesystem::path GetCookedShaderLibraryPath(const std::filesystem::path& cookedShaderRootPath)
	{
		return Paths::Normalize(cookedShaderRootPath / "CookedShaderLibrary.slib");
	}

	bool IsCookedTextureReference(const std::filesystem::path& reference)
	{
		const bool bCooked = Paths::GetLowercaseExtension(reference) == L".stex";
		return bCooked && Paths::IsRelativeAssetPath(reference);
	}

	std::optional<std::filesystem::path> ResolveCookedTexturePath(const std::filesystem::path& reference)
	{
		if (!IsCookedTextureReference(reference))
		{
			return std::nullopt;
		}

		const auto& cookedRoot = GetCookedAssetRootPath();
		const auto textureRoot = GetCookedTextureRootPath();
		for (const auto& root : {textureRoot, cookedRoot})
		{
			const auto path = root / reference;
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
		const bool bNoSuffix = !path.has_extension() && !bContainsFieldDelimiter;
		return bNoSuffix && IsRelativeAssetPath(path);
	}

	std::filesystem::path CookedSceneAsset(const std::filesystem::path& sceneAsset, const std::filesystem::path& cookedRoot)
	{
		const auto root = cookedRoot / "SceneManifests";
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

	std::filesystem::path CookedResource(CookedResourceKind kind, std::uint64_t id, const std::filesystem::path& cookedRoot)
	{
		static constexpr std::array layouts{
		    std::pair{"Meshes", ".smsh"},
		    std::pair{"Materials", ".smat"},
		    std::pair{"Skeletons", ".sskel"},
		    std::pair{"Animations", ".sanim"},
		};
		const auto index = static_cast<std::size_t>(kind);
		if (index >= layouts.size())
		{
			throw Diagnostics::Error("Invalid cooked resource kind.");
		}
		const auto [directory, extension] = layouts[index];
		return cookedRoot / directory / (Formatting::FormatHexUInt64(id) + extension);
	}
}
