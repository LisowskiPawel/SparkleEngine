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
		std::filesystem::path resolved = root.empty() ? root : std::filesystem::weakly_canonical(std::filesystem::absolute(root));
		if (resolved == resolved.root_path())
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
		const HANDLE file = CreateFileW(lockPath.c_str(), fileAccess, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, disposition, FILE_ATTRIBUTE_NORMAL, nullptr);
		OVERLAPPED offset{};
		const DWORD lockFlags = bWriting ? LOCKFILE_FAIL_IMMEDIATELY | LOCKFILE_EXCLUSIVE_LOCK : LOCKFILE_FAIL_IMMEDIATELY;
		if (file != INVALID_HANDLE_VALUE && LockFileEx(file, lockFlags, 0, 1, 0, &offset))
		{
			return file;
		}

		if (file != INVALID_HANDLE_VALUE)
		{
			CloseHandle(file);
		}

		throw Diagnostics::Error(std::format("Directory '{}' is unavailable or in use; retry after its reader or writer settles.", Strings::ToNarrow(root.native())));
	}

	void DirectoryLockRelease::operator()(void* lock) const noexcept
	{
		CloseHandle(lock);
	}

	DirectoryLock::DirectoryLock(const std::filesystem::path& root, DirectoryLockAccess access) :
		m_root(ResolveRoot(root)),
		m_lock(LockRoot(m_root, access))
	{
		if (std::filesystem::exists(m_root / IncompleteMarker))
		{
			throw Diagnostics::Error(std::format("Interrupted write at '{}'. Clean this generated output and cook again.", Strings::ToNarrow(m_root.native())));
		}
	}

	bool DirectoryLock::Contains(const std::filesystem::path& path) const
	{
		const std::optional<std::filesystem::path> relative = Paths::TryMakeRelativeUnderRoot(path, m_root);
		return relative && *relative != ".";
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
