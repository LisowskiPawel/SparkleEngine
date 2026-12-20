#include "Core/Public/Files/MappedFile.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>

#include <format>
#include <memory>
#include <string_view>
#include <system_error>

namespace Files
{
	[[noreturn]] static void ThrowFileError(const std::filesystem::path& path, std::string_view operation, DWORD error)
	{
		const auto reason = std::system_category().message(static_cast<int>(error));
		throw Diagnostics::Error(std::format("Could not {} file '{}': {}", operation, Strings::ToNarrow(path.native()), reason));
	}

	MappedFile::MappedFile(const std::filesystem::path& path, std::size_t maximumBytes)
	{
		const HANDLE handle = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
		if (handle == INVALID_HANDLE_VALUE)
		{
			ThrowFileError(path, "open", GetLastError());
		}
		std::unique_ptr<void, decltype(&CloseHandle)> file(handle, CloseHandle);
		LARGE_INTEGER size{};
		if (!GetFileSizeEx(file.get(), &size))
		{
			ThrowFileError(path, "size", GetLastError());
		}
		if (size.QuadPart <= 0 || static_cast<std::uint64_t>(size.QuadPart) > maximumBytes)
		{
			throw Diagnostics::Error(std::format("File '{}' is empty or exceeds the mapped read limit.", Strings::ToNarrow(path.native())));
		}

		const std::unique_ptr<void, decltype(&CloseHandle)> mappedHandle(CreateFileMappingW(file.get(), nullptr, PAGE_READONLY, 0, 0, nullptr), CloseHandle);
		if (!mappedHandle)
		{
			ThrowFileError(path, "map", GetLastError());
		}
		m_data = MapViewOfFile(mappedHandle.get(), FILE_MAP_READ, 0, 0, 0);
		if (m_data == nullptr)
		{
			ThrowFileError(path, "map", GetLastError());
		}
		m_size = static_cast<std::size_t>(size.QuadPart);
		m_file = file.release();
	}

	MappedFile::~MappedFile() noexcept
	{
		UnmapViewOfFile(m_data);
		CloseHandle(m_file);
	}
}
