// Coordinates processes that read and replace the files of one directory.

#include "Core/Public/Files/DirectoryLock.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>
#include <format>

namespace Files
{
	static constexpr const wchar_t* IncompleteMarker = L".write-incomplete";

	static std::filesystem::path ResolveRoot(const std::filesystem::path& root)
	{
		std::filesystem::path resolved = root;
		const bool bRootEmpty = root.empty();
		if (!bRootEmpty)
		{
			const auto absolute = std::filesystem::absolute(root);
			resolved = std::filesystem::weakly_canonical(absolute);
		}

		const bool bResolvedMatches = resolved == resolved.root_path();
		if (bResolvedMatches)
		{
			throw Diagnostics::Error("A locked directory must be a named output directory.");
		}

		return resolved;
	}

	static HANDLE LockRoot(const std::filesystem::path& root, DirectoryLockAccess access)
	{
		const bool bWriting = access == DirectoryLockAccess::Write;
		if (bWriting)
		{
			std::filesystem::create_directories(root);
		}

		const std::filesystem::path lockPath = root / ".directory-lock";
		const DWORD fileAccess = bWriting ? GENERIC_READ | GENERIC_WRITE : GENERIC_READ;
		const DWORD disposition = bWriting ? OPEN_ALWAYS : OPEN_EXISTING;
		auto* const lockPathText = lockPath.c_str();
		const HANDLE file = CreateFileW(lockPathText, fileAccess, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, disposition, FILE_ATTRIBUTE_NORMAL, nullptr);

		OVERLAPPED offset{};
		const DWORD lockFlags = bWriting ? LOCKFILE_FAIL_IMMEDIATELY | LOCKFILE_EXCLUSIVE_LOCK : LOCKFILE_FAIL_IMMEDIATELY;
		const bool bLocked = file != INVALID_HANDLE_VALUE && LockFileEx(file, lockFlags, 0, 1, 0, &offset);
		if (bLocked)
		{
			return file;
		}

		const bool bHasFile = file != INVALID_HANDLE_VALUE;
		if (bHasFile)
		{
			CloseHandle(file);
		}

		const auto& nativeRoot = root.native();
		const std::string rootText = Strings::ToNarrow(nativeRoot);
		const std::string message = std::format("Directory '{}' is unavailable or in use; retry after its reader or writer settles.", rootText);
		throw Diagnostics::Error(message);
	}

	void DirectoryLockRelease::operator()(void* lock) const noexcept
	{
		CloseHandle(lock);
	}

	DirectoryLock::DirectoryLock(const std::filesystem::path& root, DirectoryLockAccess access) :
		m_root(ResolveRoot(root)),
		m_lock(LockRoot(m_root, access))
	{
		const bool bExists = std::filesystem::exists(m_root / IncompleteMarker);
		if (bExists)
		{
			const auto& nativeRoot = m_root.native();
			const std::string rootText = Strings::ToNarrow(nativeRoot);
			const std::string message = std::format("Interrupted write at '{}'. Clean this generated output and cook again.", rootText);
			throw Diagnostics::Error(message);
		}
	}

	bool DirectoryLock::Contains(const std::filesystem::path& path) const
	{
		const std::optional<std::filesystem::path> relative = Paths::TryMakeRelativeUnderRoot(path, m_root);
		const bool bContains = relative && *relative != ".";
		return bContains;
	}

	void DirectoryLock::MarkIncomplete() const
	{
		WriteFileBytes(m_root / IncompleteMarker, {}, FileWriteMode::CreateDurable);
	}

	void DirectoryLock::ClearMarker() const
	{
		std::filesystem::remove(m_root / IncompleteMarker);
	}
}
