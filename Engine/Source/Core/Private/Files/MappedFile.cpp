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
		const auto& nativePath = path.native();
		const std::string pathText = Strings::ToNarrow(nativePath);
		const std::string operation = std::format("Could not read file '{}'", pathText);
		const auto fileHandle = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
		Windows::Handle file = Windows::OwnHandle(fileHandle);
		Windows::Require(file != nullptr, operation);

		LARGE_INTEGER size{};
		Windows::Require(GetFileSizeEx(file.get(), &size) != FALSE, operation);
		m_size = static_cast<std::size_t>(size.QuadPart);
		const bool bSizeAboveLimit = m_size > maximumBytes;
		if (bSizeAboveLimit)
		{
			const std::string message = std::format("{}: {} bytes exceed the read limit of {}.", operation, m_size, maximumBytes);
			throw Diagnostics::Error(message);
		}

		// Windows rejects a mapping of an empty file.
		const bool bHasSize = m_size != 0;
		if (bHasSize)
		{
			const Windows::Handle mapping(CreateFileMappingW(file.get(), nullptr, PAGE_READONLY, 0, 0, nullptr));
			Windows::Require(mapping != nullptr, operation);
			const auto mappingHandle = mapping.get();
			m_data = MapViewOfFile(mappingHandle, FILE_MAP_READ, 0, 0, 0);
			Windows::Require(m_data != nullptr, operation);
		}

		m_file = file.release();
	}

	MappedFile::~MappedFile() noexcept
	{
		const bool bHasData = m_data != nullptr;
		if (bHasData)
		{
			UnmapViewOfFile(m_data);
		}

		CloseHandle(m_file);
	}
}
