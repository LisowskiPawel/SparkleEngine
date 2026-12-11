#include "PCH.h"

#include "Assets/Loaders/CookedAssetFileSet.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileSetPublication.h"

#include <cerrno>
#include <format>
#include <limits>
#include <string>
#include <system_error>

#if defined(_WIN32)
  #include <Windows.h>
#else
  #include <fcntl.h>
  #include <sys/mman.h>
  #include <sys/stat.h>
  #include <unistd.h>
#endif

namespace Assets
{
	CookedAssetFileSet::MappedFile::MappedFile(void* data, std::size_t size) noexcept :
	    m_data(data),
	    m_size(size)
	{
	}

	CookedAssetFileSet::MappedFile::~MappedFile() noexcept
	{
#if defined(_WIN32)
		UnmapViewOfFile(m_data);
#else
		munmap(m_data, m_size);
#endif
	}

	static std::string FormatSystemError(unsigned long error)
	{
		return std::system_category().message(static_cast<int>(error));
	}

	CookedAssetFileSet::MappedFile CookedAssetFileSet::Map(const std::filesystem::path& path) const
	{
		if (m_stop.stop_requested())
		{
			throw Diagnostics::Error("Cooked asset read cancelled.");
		}
		if (!m_publication.Contains(path))
		{
			throw Diagnostics::Error(std::format("Cooked asset '{}' escapes its pinned publication scope.", path.generic_string()));
		}
#if defined(_WIN32)
		const HANDLE fileHandle = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
		if (fileHandle == INVALID_HANDLE_VALUE)
		{
			const unsigned long error = GetLastError();
			const std::string errorMessage = FormatSystemError(error);
			throw Diagnostics::Error(std::format("Could not open cooked asset '{}': {}", path.generic_string(), errorMessage));
		}

		LARGE_INTEGER fileSize{};
		if (!GetFileSizeEx(fileHandle, &fileSize))
		{
			const unsigned long error = GetLastError();
			CloseHandle(fileHandle);
			const std::string errorMessage = FormatSystemError(error);
			throw Diagnostics::Error(std::format("Could not determine the size of cooked asset '{}': {}", path.generic_string(), errorMessage));
		}
		if (fileSize.QuadPart <= 0 || static_cast<unsigned long long>(fileSize.QuadPart) > (std::numeric_limits<std::size_t>::max)())
		{
			CloseHandle(fileHandle);
			throw Diagnostics::Error(std::format("Cooked asset '{}' has an unsupported empty or oversized payload.", path.generic_string()));
		}

		const HANDLE mappingHandle = CreateFileMappingW(fileHandle, nullptr, PAGE_READONLY, 0, 0, nullptr);
		if (mappingHandle == nullptr)
		{
			const unsigned long error = GetLastError();
			CloseHandle(fileHandle);
			const std::string errorMessage = FormatSystemError(error);
			throw Diagnostics::Error(std::format("Could not map cooked asset '{}': {}", path.generic_string(), errorMessage));
		}

		void* const data = MapViewOfFile(mappingHandle, FILE_MAP_READ, 0, 0, 0);
		const unsigned long mapError = data == nullptr ? GetLastError() : ERROR_SUCCESS;
		CloseHandle(mappingHandle);
		CloseHandle(fileHandle);
		if (data == nullptr)
		{
			const std::string errorMessage = FormatSystemError(mapError);
			throw Diagnostics::Error(std::format("Could not map cooked asset '{}': {}", path.generic_string(), errorMessage));
		}

		return MappedFile(data, static_cast<std::size_t>(fileSize.QuadPart));
#else
		const int descriptor = open(path.c_str(), O_RDONLY);
		if (descriptor < 0)
		{
			const int error = errno;
			const std::string errorMessage = std::generic_category().message(error);
			throw Diagnostics::Error(std::format("Could not open cooked asset '{}': {}", path.generic_string(), errorMessage));
		}

		struct stat status{};
		if (fstat(descriptor, &status) != 0)
		{
			const int error = errno;
			close(descriptor);
			const std::string errorMessage = std::generic_category().message(error);
			throw Diagnostics::Error(std::format("Could not determine the size of cooked asset '{}': {}", path.generic_string(), errorMessage));
		}
		if (status.st_size <= 0 || static_cast<unsigned long long>(status.st_size) > (std::numeric_limits<std::size_t>::max)())
		{
			close(descriptor);
			throw Diagnostics::Error(std::format("Cooked asset '{}' has an unsupported empty or oversized payload.", path.generic_string()));
		}

		const std::size_t fileSize = static_cast<std::size_t>(status.st_size);
		void* const data = mmap(nullptr, fileSize, PROT_READ, MAP_PRIVATE, descriptor, 0);
		const int mapError = data == MAP_FAILED ? errno : 0;
		close(descriptor);
		if (data == MAP_FAILED)
		{
			const std::string errorMessage = std::generic_category().message(mapError);
			throw Diagnostics::Error(std::format("Could not map cooked asset '{}': {}", path.generic_string(), errorMessage));
		}

		return MappedFile(data, fileSize);
#endif
	}

	CookedAssetFileSet::CookedAssetFileSet(const Files::FileSetReadScope& publication, CookedAssetAllocationBudget& budget, std::stop_token stop) :
	    m_budget(budget),
	    m_publication(publication),
	    m_stop(stop)
	{
	}
}
