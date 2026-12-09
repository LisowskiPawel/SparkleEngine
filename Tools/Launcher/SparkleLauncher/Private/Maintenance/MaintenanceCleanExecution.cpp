#include "Maintenance/MaintenanceCleanExecution.h"
#include "Maintenance/MaintenanceCleanSteps.h"
#include "Core/Public/Strings/StringUtils.h"

#include <system_error>

#if defined(_WIN32)
  #include <Windows.h>
#endif

namespace SparkleLauncher
{
	static std::filesystem::path NormalizePathForCompare(const std::filesystem::path& path)
	{
		std::error_code errorCode;
		const std::filesystem::path absolutePath = std::filesystem::absolute(path, errorCode);
		return (errorCode ? path : absolutePath).lexically_normal();
	}

	static bool PathsEqual(const std::filesystem::path& left, const std::filesystem::path& right)
	{
#if defined(_WIN32)
		return CompareStringOrdinal(left.c_str(), -1, right.c_str(), -1, TRUE) == CSTR_EQUAL;
#else
		return left == right;
#endif
	}

	static bool IsSameOrDescendantPath(const std::filesystem::path& candidate, const std::filesystem::path& ancestor)
	{
		const std::filesystem::path normalizedCandidate = NormalizePathForCompare(candidate);
		const std::filesystem::path normalizedAncestor = NormalizePathForCompare(ancestor);
		auto candidateIt = normalizedCandidate.begin();
		auto ancestorIt = normalizedAncestor.begin();
		for (; ancestorIt != normalizedAncestor.end(); ++ancestorIt, ++candidateIt)
		{
			if (candidateIt == normalizedCandidate.end() || !PathsEqual(*candidateIt, *ancestorIt))
			{
				return false;
			}
		}
		return true;
	}

	static std::filesystem::path MakePlatformDeletePath(const std::filesystem::path& path)
	{
#if defined(_WIN32)
		std::error_code errorCode;
		const std::filesystem::path absolutePath = std::filesystem::absolute(path, errorCode);
		std::filesystem::path candidate = errorCode ? path : absolutePath;
		const std::wstring& nativePath = candidate.native();
		if (nativePath.rfind(LR"(\\?\)", 0) == 0)
		{
			return candidate;
		}
		if (nativePath.rfind(LR"(\\)", 0) == 0)
		{
			return std::filesystem::path(std::wstring(LR"(\\?\UNC\)") + nativePath.substr(2));
		}
		return std::filesystem::path(std::wstring(LR"(\\?\)") + nativePath);
#else
		return path;
#endif
	}

	static std::string DescribeCleanError(const std::error_code& error)
	{
#if defined(_WIN32)
		if (error.category() == std::system_category())
		{
			wchar_t message[512]{};
			const DWORD length = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error.value(), 0, message, 512, nullptr);
			if (length != 0)
			{
				const std::wstring_view description(message, length);
				return Strings::ToNarrow(description.substr(0, description.find_last_not_of(L"\r\n") + 1));
			}
			return "Windows error " + std::to_string(error.value());
		}
#endif
		return error.message();
	}

	static bool FailCleanPath(const std::filesystem::path& path, const std::error_code& error, std::string& outErrorMessage)
	{
		outErrorMessage = "Clean blocked while inspecting or removing '" + Strings::ToNarrow(path.wstring()) + "': " + DescribeCleanError(error);
		return false;
	}

	static bool InspectCleanPath(const std::filesystem::path& path, std::filesystem::file_status& status, std::string& outErrorMessage)
	{
		std::error_code error;
		status = std::filesystem::status(path, error);

#if defined(_WIN32)
		// Win32 invalid-name errors also map to the generic missing-file condition.
		const bool bMissing = error == std::error_code(ERROR_FILE_NOT_FOUND, std::system_category()) || error == std::error_code(ERROR_PATH_NOT_FOUND, std::system_category());
#else
		const bool bMissing = error == std::errc::no_such_file_or_directory || error == std::errc::not_a_directory;
#endif
		if (error && !bMissing)
		{
			return FailCleanPath(path, error, outErrorMessage);
		}
		return true;
	}

	static bool IsRedirected(const std::filesystem::path& path)
	{
#if defined(_WIN32)
		const auto attributes = GetFileAttributesW(MakePlatformDeletePath(path).c_str());
		return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT);
#else
		std::error_code error;
		return std::filesystem::is_symlink(std::filesystem::symlink_status(path, error));
#endif
	}

	static bool RemovePath(const std::filesystem::path& path, std::string& outErrorMessage)
	{
		const auto deletePath = MakePlatformDeletePath(path);
		std::error_code error;
		std::filesystem::remove(deletePath, error);
		if (!error)
		{
			return true;
		}
		if (error != std::errc::directory_not_empty || IsRedirected(path))
		{
			return FailCleanPath(path, error, outErrorMessage);
		}

		for (std::filesystem::directory_iterator entry(deletePath, error), end; !error && entry != end; entry.increment(error))
		{
			if (!RemovePath(path / entry->path().filename(), outErrorMessage))
			{
				return false;
			}
		}
		if (!error)
		{
			std::filesystem::remove(deletePath, error);
		}
		return !error || FailCleanPath(path, error, outErrorMessage);
	}

	static bool RemovePathPreservingChildren(const std::filesystem::path& path, const std::vector<std::filesystem::path>& preservedPaths, std::string& outErrorMessage)
	{
		bool bHasPreservedDescendant = false;
		for (const std::filesystem::path& preservedPath : preservedPaths)
		{
			if (PathsEqual(NormalizePathForCompare(path), NormalizePathForCompare(preservedPath)))
			{
				outErrorMessage.clear();
				return true;
			}
			bHasPreservedDescendant = bHasPreservedDescendant || IsSameOrDescendantPath(preservedPath, path);
		}
		if (!bHasPreservedDescendant || IsRedirected(path))
		{
			return RemovePath(path, outErrorMessage);
		}
		std::filesystem::file_status status;
		if (!InspectCleanPath(path, status, outErrorMessage))
		{
			return false;
		}
		if (!std::filesystem::is_directory(status))
		{
			return RemovePath(path, outErrorMessage);
		}

		std::error_code error;
		std::filesystem::directory_iterator entry(path, error);
		const std::filesystem::directory_iterator end;
		while (!error && entry != end)
		{
			if (!RemovePathPreservingChildren(entry->path(), preservedPaths, outErrorMessage))
			{
				return false;
			}
			entry.increment(error);
		}
		if (error)
		{
			return FailCleanPath(path, error, outErrorMessage);
		}
		const bool bEmpty = std::filesystem::is_empty(path, error);
		if (error)
		{
			return FailCleanPath(path, error, outErrorMessage);
		}
		return !bEmpty || RemovePath(path, outErrorMessage);
	}

	bool RunCleanStep(const MaintenanceCleanStep& step, const std::filesystem::path& workspaceRoot, std::string& outErrorMessage)
	{
		const auto& path = step.DestructivePath;
		const auto relative = NormalizePathForCompare(path).lexically_relative(NormalizePathForCompare(workspaceRoot));
		if (relative.empty() || relative == "." || *relative.begin() == "..")
		{
			outErrorMessage = "Clean target is outside the workspace: " + path.string();
			return false;
		}

		auto directory = workspaceRoot;
		for (const auto& component : relative)
		{
			directory /= component;
			if (IsRedirected(directory))
			{
				outErrorMessage = "Clean target crosses a filesystem redirect: " + directory.string();
				return false;
			}
		}

		return RemovePathPreservingChildren(path, step.PreservedPaths, outErrorMessage);
	}
}
