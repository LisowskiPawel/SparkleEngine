// Declares a bounds-checked reader of trivially copyable values over a byte span.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <type_traits>
#include <vector>

namespace Files
{
	class BinarySpanReader final
	{
	public:
		explicit SPARKLE_CORE_API BinarySpanReader(std::span<const std::uint8_t> bytes) noexcept;

		template <typename T> T Read()
		{
			static_assert(std::is_trivially_copyable_v<T>);
			T value;
			const std::span<const std::uint8_t> bytes = ReadBytes(sizeof(T));
			std::memcpy(&value, bytes.data(), bytes.size());
			return value;
		}

		template <typename T> std::vector<T> ReadArray(std::size_t count)
		{
			static_assert(std::is_trivially_copyable_v<T>);
			const std::span<const std::uint8_t> bytes = ReadArrayBytes(count, sizeof(T));
			std::vector<T> values(count);
			if (!bytes.empty())
			{
				std::memcpy(values.data(), bytes.data(), bytes.size());
			}
			return values;
		}

		SPARKLE_CORE_API std::span<const std::uint8_t> ReadArrayBytes(std::size_t count, std::size_t elementSize);
		SPARKLE_CORE_API std::span<const std::uint8_t> ReadBytes(std::size_t byteCount);
		SPARKLE_CORE_API std::string ReadString(std::size_t byteCount);

		std::size_t GetRemainingByteCount() const noexcept { return m_bytes.size(); }

	private:
		std::span<const std::uint8_t> m_bytes;
	};
}
