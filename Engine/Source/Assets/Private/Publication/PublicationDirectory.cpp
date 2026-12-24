#include "Publication/PublicationDirectory.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>

namespace Files
{
	static constexpr auto IncompletePublicationMarker = L".publication-incomplete";

	static std::filesystem::path ResolveRoot(const std::filesystem::path& root)
	{
		auto resolved = root.empty() ? root : std::filesystem::weakly_canonical(std::filesystem::absolute(root));
		if (resolved == resolved.root_path())
		{
			throw Diagnostics::Error("Publication root must be a named output directory.");
		}
		return resolved;
	}

	static HANDLE LockRoot(const std::filesystem::path& root, PublicationAccess access)
	{
		const bool bWriting = access == PublicationAccess::Write;
		if (bWriting)
		{
			std::filesystem::create_directories(root);
		}

		const auto path = root / ".publication-lock";
		const DWORD fileAccess = bWriting ? GENERIC_READ | GENERIC_WRITE : GENERIC_READ;
		const DWORD disposition = bWriting ? OPEN_ALWAYS : OPEN_EXISTING;
		const HANDLE file = CreateFileW(path.c_str(), fileAccess, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, disposition, FILE_ATTRIBUTE_NORMAL, nullptr);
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
		throw Diagnostics::Error(std::format("Publication directory '{}' is unavailable or in use; retry after its reader or writer settles.", Strings::ToNarrow(root.native())));
	}

	PublicationDirectory::PublicationDirectory(const std::filesystem::path& root, PublicationAccess access) :
		m_root(ResolveRoot(root)),
		m_lock(LockRoot(m_root, access), &CloseHandle)
	{
		if (std::filesystem::exists(m_root / IncompletePublicationMarker))
		{
			throw Diagnostics::Error(std::format("Incomplete publication at '{}'. Clean this generated output and cook again.", Strings::ToNarrow(m_root.native())));
		}
	}

	bool PublicationDirectory::Contains(const std::filesystem::path& path) const
	{
		const auto relative = Paths::TryMakeRelativeUnderRoot(path, m_root);
		return relative && *relative != ".";
	}

	void PublicationDirectory::MarkIncomplete() const
	{
		WriteFileBytes(m_root / IncompletePublicationMarker, {}, FileWriteMode::CreateDurable);
	}

	void PublicationDirectory::ClearMarker() const
	{
		std::filesystem::remove(m_root / IncompletePublicationMarker);
	}
}
