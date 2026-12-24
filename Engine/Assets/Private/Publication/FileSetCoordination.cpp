#include "Publication/FileSetCoordination.h"
#include "Publication/FileSetReplacement.h"
#include "Assets/Public/Publication/FileSetPublication.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>
#include <system_error>
#include <utility>

namespace Files
{
	static constexpr auto IncompletePublicationMarker = L".publication-incomplete";

	std::filesystem::path ResolvePublicationRoot(const std::filesystem::path& root)
	{
		if (root.empty())
		{
			throw Diagnostics::Error("Publication root is empty.");
		}
		std::error_code error;
		const auto absoluteRoot = std::filesystem::absolute(root);
		auto normalized = std::filesystem::weakly_canonical(absoluteRoot, error);
		const bool bRootResolved = !error;
		const bool bVolumeRoot = bRootResolved && normalized == normalized.root_path();
		if (!bRootResolved || bVolumeRoot)
		{
			throw Diagnostics::Error("Publication root must be a named output directory.");
		}
		return normalized;
	}

	static void RequireCompletePublication(const std::filesystem::path& root)
	{
		std::error_code error;
		const bool bPublicationIncomplete = std::filesystem::exists(root / IncompletePublicationMarker, error);
		const bool bMarkerChecked = !error;
		if (bPublicationIncomplete || !bMarkerChecked)
		{
			const std::string message = std::format("Incomplete publication at '{}'. Clean this generated output and cook again.", Strings::ToNarrow(root.native()));
			throw Diagnostics::Error(message);
		}
	}

	static PublicationLock AcquirePublicationLock(const std::filesystem::path& root, PublicationAccess access)
	{
		const bool bWriting = access == PublicationAccess::Write;
		std::error_code error;
		if (bWriting)
		{
			std::filesystem::create_directories(root, error);
		}
		if (error)
		{
			const std::string message = std::format("Could not create publication directory '{}': {}", Strings::ToNarrow(root.native()), error.message());
			throw Diagnostics::Error(message);
		}

		const auto lockPath = root / ".publication-lock";

		const HANDLE file = CreateFileW(
		    lockPath.c_str(),
		    GENERIC_READ | (bWriting ? GENERIC_WRITE : 0),
		    FILE_SHARE_READ | FILE_SHARE_WRITE,
		    nullptr,
		    bWriting ? OPEN_ALWAYS : OPEN_EXISTING,
		    FILE_ATTRIBUTE_NORMAL,
		    nullptr);
		PublicationLock lock(file == INVALID_HANDLE_VALUE ? nullptr : file, &CloseHandle);

		OVERLAPPED offset{};
		const DWORD flags = LOCKFILE_FAIL_IMMEDIATELY | (bWriting ? LOCKFILE_EXCLUSIVE_LOCK : 0);
		const bool bLocked = lock && LockFileEx(lock.get(), flags, 0, 1, 0, &offset);
		if (!bLocked)
		{
			const std::string message = std::format("Publication directory '{}' is unavailable or in use; retry after its reader or writer settles.", Strings::ToNarrow(root.native()));
			throw Diagnostics::Error(message);
		}

		RequireCompletePublication(root);
		return lock;
	}

	LockedPublication::LockedPublication(std::filesystem::path root, PublicationAccess access) :
	    Root(std::move(root)),
	    Lock(AcquirePublicationLock(Root, access))
	{
	}

	void ClearPublicationMarkers(std::span<const LockedPublication> publications)
	{
		for (const auto& publication : publications)
		{
			RemovePublicationFile(publication.Root / IncompletePublicationMarker);
		}
	}

	void RemovePublicationFile(const std::filesystem::path& path)
	{
		std::error_code error;
		std::filesystem::remove(path, error);
		if (error)
		{
			const std::string message = std::format("Could not remove publication file '{}': {}", Strings::ToNarrow(path.native()), error.message());
			throw Diagnostics::Error(message);
		}
	}

	void MarkPublicationsIncomplete(std::span<const LockedPublication> publications)
	{
		for (const auto& publication : publications)
		{
			std::string error;
			if (!TryWriteNewFileDurable(publication.Root / IncompletePublicationMarker, {}, error))
			{
				const std::string message = std::format("Could not mark publication at '{}': {}", Strings::ToNarrow(publication.Root.native()), error);
				throw Diagnostics::Error(message);
			}
		}
	}

	struct FileSetReadScope::Implementation final
	{
		LockedPublication Publication;
		std::stop_token Stop;
	};

	FileSetReadScope::FileSetReadScope(const std::filesystem::path& root, std::stop_token stop) :
	    m_implementation(std::make_unique<Implementation>(LockedPublication(ResolvePublicationRoot(root), PublicationAccess::Read), stop))
	{
	}

	FileSetReadScope::~FileSetReadScope() = default;

	bool FileSetReadScope::Contains(const std::filesystem::path& path) const
	{
		return IsPublicationMember(path, m_implementation->Publication.Root);
	}

	MappedFile FileSetReadScope::Map(const std::filesystem::path& path) const
	{
		if (m_implementation->Stop.stop_requested())
		{
			throw Diagnostics::Error("Published file read cancelled.");
		}
		if (!Contains(path))
		{
			throw Diagnostics::Error(std::format("Published file '{}' escapes its pinned publication scope.", path.generic_string()));
		}

		return MappedFile(path);
	}
}
