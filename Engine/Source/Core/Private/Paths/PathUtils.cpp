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
		return TryMakeRelativeUnderRoot(path, root).has_value();
	}

	std::optional<std::filesystem::path> TryMakeRelativeUnderRoot(const std::filesystem::path& path, const std::filesystem::path& root)
	{
		if (path.empty() || root.empty())
		{
			return std::nullopt;
		}

		// The relative path is empty after an error or when the paths have different roots.
		std::error_code error;
		std::filesystem::path relativePath = std::filesystem::relative(path, root, error);
		const bool bContained = !relativePath.empty() && *relativePath.begin() != "..";
		return bContained ? std::optional(std::move(relativePath)) : std::nullopt;
	}

	std::filesystem::path Normalize(const std::filesystem::path& path)
	{
		if (path.empty())
		{
			return {};
		}

		std::filesystem::path normalized = std::filesystem::absolute(path);
		std::error_code error;
		const std::filesystem::path canonical = std::filesystem::weakly_canonical(normalized, error);
		return error ? normalized.make_preferred() : canonical;
	}

	std::string MakeSafePathComponent(std::string_view value)
	{
		constexpr std::string_view allowed = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.";
		std::string result(value);
		std::ranges::replace_if(result, [allowed](char character) { return allowed.find(character) == std::string_view::npos; }, '_');
		return result;
	}

	static std::wstring ToLowercase(std::wstring text)
	{
		std::ranges::transform(text, text.begin(), [](wchar_t value) { return static_cast<wchar_t>(std::towlower(value)); });
		return text;
	}

	std::wstring MakePathKey(const std::filesystem::path& path)
	{
		return ToLowercase(Normalize(path).generic_wstring());
	}

	std::wstring GetLowercaseExtension(const std::filesystem::path& path)
	{
		return ToLowercase(path.extension().wstring());
	}
}
