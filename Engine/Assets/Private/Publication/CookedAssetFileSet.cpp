#include "Assets/Public/Publication/CookedAssetFileSet.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Publication/FileSetPublication.h"

#include <Windows.h>

#include <filesystem>
#include <format>
#include <limits>
#include <memory>
#include <string_view>
#include <system_error>

namespace Assets
{
	CookedAssetFileSet::MappedFile::MappedFile(void* data, std::size_t size) noexcept :
	    m_data(data),
	    m_size(size)
	{
	}

	CookedAssetFileSet::MappedFile::~MappedFile() noexcept
	{
		UnmapViewOfFile(m_data);
	}

	[[noreturn]] static void ThrowFileError(const std::filesystem::path& path, std::string_view operation, DWORD error)
	{
		const auto message = std::system_category().message(static_cast<int>(error));
		throw Diagnostics::Error(std::format("Could not {} cooked asset '{}': {}", operation, path.generic_string(), message));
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
			throw Diagnostics::Error(std::format("Cooked asset '{}' has an unsupported empty or oversized payload.", path.generic_string()));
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

	CookedAssetFileSet::CookedAssetFileSet(const Files::FileSetReadScope& publication, CookedAssetAllocationBudget& budget, std::stop_token stop) :
	    m_budget(budget),
	    m_publication(publication),
	    m_stop(stop)
	{
	}
}
