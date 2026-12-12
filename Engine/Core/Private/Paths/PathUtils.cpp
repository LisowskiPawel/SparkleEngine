#include "PCH.h"

#include "Core/Public/Paths/PathUtils.h"
#include "Paths/PathFormatting.h"

#include <algorithm>
#include <cwctype>
#include <system_error>

namespace Paths
{
	bool IsUnderRoot(const std::filesystem::path& path, const std::filesystem::path& root)
	{
		return TryMakeRelativeUnderRoot(path, root).has_value();
	}

	std::optional<std::filesystem::path> TryMakeRelativeUnderRoot(const std::filesystem::path& path, const std::filesystem::path& root)
	{
		const bool bHasPath = !path.empty();
		const bool bHasRoot = !root.empty();
		if (!bHasPath || !bHasRoot)
		{
			return std::nullopt;
		}

		std::error_code ec;
		std::filesystem::path relativePath = std::filesystem::relative(path, root, ec);
		const bool bRelativePathResolved = !ec;
		const bool bHasRelativePath = !relativePath.empty();
		if (!bRelativePathResolved || !bHasRelativePath)
		{
			return std::nullopt;
		}
		const bool bAbsolutePath = relativePath.is_absolute();
		const bool bTraversesParent = *relativePath.begin() == "..";
		if (bAbsolutePath || bTraversesParent)
		{
			return std::nullopt;
		}

		return relativePath;
	}

	std::filesystem::path Normalize(const std::filesystem::path& path)
	{
		if (path.empty())
		{
			return {};
		}

		auto normalized = path.is_relative() ? std::filesystem::absolute(path) : path;
		normalized.make_preferred();

		std::error_code ec;
		if (auto canonical = std::filesystem::weakly_canonical(normalized, ec); !ec)
		{
			return canonical;
		}
		return normalized;
	}

	std::string MakeSafePathComponent(std::string_view value)
	{
		constexpr std::string_view allowedPunctuation = "_-.";
		std::string result;
		result.reserve(value.size());
		for (const char character : value)
		{
			const bool bAlphanumeric = PathFormatting::IsAsciiAlphaNumeric(character);
			const bool bAllowed = bAlphanumeric || allowedPunctuation.find(character) != std::string_view::npos;
			result.push_back(bAllowed ? character : '_');
		}
		return result;
	}

	std::wstring MakePathKey(const std::filesystem::path& path)
	{
		const std::filesystem::path normalizedPath = Normalize(path);
		if (normalizedPath.empty())
		{
			return {};
		}

		std::wstring key = normalizedPath.generic_wstring();
		std::transform(key.begin(), key.end(), key.begin(), [](wchar_t value) { return static_cast<wchar_t>(std::towlower(value)); });
		return key;
	}

	std::wstring GetLowercaseExtension(const std::filesystem::path& path)
	{
		std::wstring extension = path.extension().wstring();
		std::transform(extension.begin(), extension.end(), extension.begin(), [](wchar_t value) { return static_cast<wchar_t>(std::towlower(value)); });
		return extension;
	}
}
