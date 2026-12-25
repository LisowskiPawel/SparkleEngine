// Read-only access to a whole file's bytes without copying them.

#include "Core/Public/Files/MappedFile.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Windows/WindowsError.h"

#include <format>

namespace Files
{
	MappedFile::MappedFile(const std::filesystem::path& path, std::size_t maximumBytes)
	{
		const std::string operation = std::format("Could not read file '{}'", Strings::ToNarrow(path.native()));
		Windows::Handle file = Windows::OwnHandle(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr));
		Windows::Require(file != nullptr, operation);

		LARGE_INTEGER size{};
		Windows::Require(GetFileSizeEx(file.get(), &size) != FALSE, operation);
		m_size = static_cast<std::size_t>(size.QuadPart);
		if (m_size > maximumBytes)
		{
			throw Diagnostics::Error(std::format("{}: {} bytes exceed the read limit of {}.", operation, m_size, maximumBytes));
		}

		// Windows rejects a mapping of an empty file.
		if (m_size != 0)
		{
			const Windows::Handle mapping(CreateFileMappingW(file.get(), nullptr, PAGE_READONLY, 0, 0, nullptr));
			Windows::Require(mapping != nullptr, operation);
			m_data = MapViewOfFile(mapping.get(), FILE_MAP_READ, 0, 0, 0);
			Windows::Require(m_data != nullptr, operation);
		}

		m_file = file.release();
	}

	MappedFile::~MappedFile() noexcept
	{
		if (m_data != nullptr)
		{
			UnmapViewOfFile(m_data);
		}

		CloseHandle(m_file);
	}
}
