#include "Publication/FileSetCoordination.h"
#include "Assets/Public/Publication/FileSetPublication.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>
#include <limits>
#include <system_error>
#include <unordered_set>
#include <utility>

namespace Files
{
	static constexpr auto IncompletePublicationMarker = L".publication-incomplete";

	static std::filesystem::path PublicationRoot(const std::filesystem::path& root)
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

	void ClosePublicationLock::operator()(HANDLE handle) const noexcept
	{
		CloseHandle(handle);
	}

	PublicationLock AcquirePublicationLock(const std::filesystem::path& root, bool bWriting)
	{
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
		PublicationLock lock(file == INVALID_HANDLE_VALUE ? nullptr : file);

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

	std::vector<std::filesystem::path> PublicationRoots(std::span<const std::filesystem::path> roots)
	{
		std::vector<std::filesystem::path> result;
		std::unordered_set<std::wstring> keys;
		for (const auto& root : roots)
		{
			const auto normalized = PublicationRoot(root);
			auto key = Paths::MakePathKey(normalized);
			const bool bInserted = keys.insert(std::move(key)).second;
			if (bInserted)
			{
				result.push_back(normalized);
			}
		}
		return result;
	}

	void ClearPublicationMarkers(std::span<const std::filesystem::path> roots)
	{
		for (const auto& root : roots)
		{
			RemovePublicationFile(root / IncompletePublicationMarker);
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

	void MarkPublicationsIncomplete(std::span<const std::filesystem::path> roots)
	{
		for (const auto& root : roots)
		{
			std::string error;
			if (!TryWriteNewFileDurable(root / IncompletePublicationMarker, {}, error))
			{
				const std::string message = std::format("Could not mark publication at '{}': {}", Strings::ToNarrow(root.native()), error);
				throw Diagnostics::Error(message);
			}
		}
	}

	struct FileSetReadScope::Implementation final
	{
		explicit Implementation(const std::filesystem::path& root, std::stop_token stop) :
			Root(PublicationRoot(root)),
			Lock(AcquirePublicationLock(Root, false)),
			Stop(stop)
		{
		}

		std::filesystem::path Root;
		PublicationLock Lock;
		std::stop_token Stop;
	};

	FileSetReadScope::FileSetReadScope(const std::filesystem::path& root, std::stop_token stop) :
		m_implementation(std::make_unique<Implementation>(root, stop))
	{
	}

	FileSetReadScope::~FileSetReadScope() = default;

	bool FileSetReadScope::Contains(const std::filesystem::path& path) const
	{
		const auto relativePath = Paths::TryMakeRelativeUnderRoot(path, m_implementation->Root);
		return relativePath && *relativePath != ".";
	}

	FileSetReadScope::MappedFile::MappedFile(void* data, std::size_t size) noexcept :
		m_data(data),
		m_size(size)
	{
	}

	FileSetReadScope::MappedFile::~MappedFile() noexcept
	{
		UnmapViewOfFile(m_data);
	}

	[[noreturn]] static void ThrowFileError(const std::filesystem::path& path, std::string_view operation, DWORD error)
	{
		const auto message = std::system_category().message(static_cast<int>(error));
		throw Diagnostics::Error(std::format("Could not {} published file '{}': {}", operation, path.generic_string(), message));
	}

	FileSetReadScope::MappedFile FileSetReadScope::Map(const std::filesystem::path& path) const
	{
		if (m_implementation->Stop.stop_requested())
		{
			throw Diagnostics::Error("Published file read cancelled.");
		}
		if (!Contains(path))
		{
			throw Diagnostics::Error(std::format("Published file '{}' escapes its pinned publication scope.", path.generic_string()));
		}

		const HANDLE handle = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
		if (handle == INVALID_HANDLE_VALUE)
		{
			ThrowFileError(path, "open", GetLastError());
		}
		const std::unique_ptr<void, decltype(&CloseHandle)> file(handle, CloseHandle);

		LARGE_INTEGER size{};
		if (!GetFileSizeEx(file.get(), &size))
		{
			ThrowFileError(path, "size", GetLastError());
		}
		const bool bOversized = static_cast<unsigned long long>(size.QuadPart) > (std::numeric_limits<std::size_t>::max)();
		if (size.QuadPart <= 0 || bOversized)
		{
			throw Diagnostics::Error(std::format("Published file '{}' has an unsupported empty or oversized payload.", path.generic_string()));
		}

		const std::unique_ptr<void, decltype(&CloseHandle)> mapping(CreateFileMappingW(file.get(), nullptr, PAGE_READONLY, 0, 0, nullptr), CloseHandle);
		if (!mapping)
		{
			ThrowFileError(path, "map", GetLastError());
		}
		void* const data = MapViewOfFile(mapping.get(), FILE_MAP_READ, 0, 0, 0);
		if (!data)
		{
			ThrowFileError(path, "map", GetLastError());
		}
		return MappedFile(data, static_cast<std::size_t>(size.QuadPart));
	}
}
