#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <system_error>

namespace Filesystem
{
	bool IsCookedTextureReference(const std::filesystem::path& reference)
	{
		const bool bCooked = Paths::GetLowercaseExtension(reference) == L".stex";
		const bool bRelative = !reference.has_root_path() && std::ranges::none_of(reference, [](const auto& part) { return part == L"." || part == L".."; });
		return bCooked && bRelative;
	}

	static std::optional<std::filesystem::path> ResolveTextureFile(const std::filesystem::path& path, const std::filesystem::path& textureRoot)
	{
		std::error_code error;
		if (!std::filesystem::is_regular_file(path, error) || !Paths::IsUnderRoot(path, textureRoot))
		{
			return std::nullopt;
		}
		return Paths::Normalize(path);
	}

	std::optional<std::filesystem::path> ResolveCookedTexturePath(const std::filesystem::path& reference)
	{
		if (!IsCookedTextureReference(reference))
		{
			return std::nullopt;
		}
		const auto textureRoot = GetCookedTextureRootPath();
		if (const auto path = ResolveTextureFile(textureRoot / reference, textureRoot))
		{
			return path;
		}
		return ResolveTextureFile(GetCookedAssetRootPath() / reference, textureRoot);
	}
}
