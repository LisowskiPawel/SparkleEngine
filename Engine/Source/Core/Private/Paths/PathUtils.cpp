// Path operations shared across modules: canonical form, containment under a root and comparison keys.

#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <cwctype>
#include <system_error>
#include <utility>

namespace Paths
{
	bool IsUnderRoot(const std::filesystem::path& path, const std::filesystem::path& root)
	{
		const bool bUnderRoot = TryMakeRelativeUnderRoot(path, root).has_value();
		return bUnderRoot;
	}

	std::optional<std::filesystem::path> TryMakeRelativeUnderRoot(const std::filesystem::path& path, const std::filesystem::path& root)
	{
		const bool bMissingPath = path.empty() || root.empty();
		if (bMissingPath)
		{
			return std::nullopt;
		}

		// The relative path is empty after an error or when the paths have different roots.
		std::error_code error;
		std::filesystem::path relativePath = std::filesystem::relative(path, root, error);
		const bool bContained = !relativePath.empty() && *relativePath.begin() != "..";
		const auto makeRelativeUnderRoot = bContained ? std::optional(std::move(relativePath)) : std::nullopt;
		return makeRelativeUnderRoot;
	}

	std::filesystem::path Normalize(const std::filesystem::path& path)
	{
		const bool bPathEmpty = path.empty();
		if (bPathEmpty)
		{
			return {};
		}

		std::filesystem::path normalized = std::filesystem::absolute(path);
		std::error_code error;
		const std::filesystem::path canonical = std::filesystem::weakly_canonical(normalized, error);
		const auto normalize = error ? normalized.make_preferred() : canonical;
		return normalize;
	}

	std::string MakeSafePathComponent(std::string_view value)
	{
		constexpr std::string_view allowed = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.";
		std::string result(value);
		std::ranges::replace_if(
			result,
			[allowed](char character)
			{
				const bool bMatches = allowed.find(character) == std::string_view::npos;
				return bMatches;
			},
			'_');
		return result;
	}

	static std::wstring ToLowercase(std::wstring text)
	{
		std::ranges::transform(
			text,
			text.begin(),
			[](wchar_t value)
			{
				auto convertedValue = static_cast<wchar_t>(std::towlower(value));
				return convertedValue;
			});
		return text;
	}

	std::wstring MakePathKey(const std::filesystem::path& path)
	{
		auto pathKey = ToLowercase(Normalize(path).generic_wstring());
		return pathKey;
	}

	std::wstring GetLowercaseExtension(const std::filesystem::path& path)
	{
		auto lowercaseExtension = ToLowercase(path.extension().wstring());
		return lowercaseExtension;
	}
}
