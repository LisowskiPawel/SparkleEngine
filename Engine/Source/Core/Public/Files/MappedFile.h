// Read-only access to a whole file's bytes without copying them.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <filesystem>
#include <limits>
#include <span>

namespace Files
{
	class SPARKLE_CORE_API MappedFile final
	{
	public:
		explicit MappedFile(const std::filesystem::path& path, std::size_t maximumBytes = (std::numeric_limits<std::size_t>::max)());
		~MappedFile() noexcept;

		MappedFile(const MappedFile&) = delete;
		MappedFile& operator=(const MappedFile&) = delete;

		std::span<const std::uint8_t> GetBytes() const noexcept
		{
			std::span<const std::uint8_t> bytes = {static_cast<const std::uint8_t*>(m_data), m_size};
			return bytes;
		}

	private:
		void* m_file = nullptr;
		const void* m_data = nullptr;
		std::size_t m_size = 0;
	};
}
