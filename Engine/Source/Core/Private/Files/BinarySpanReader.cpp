// Reads binary values out of loaded bytes and rejects any read past their end.

#include "Core/Public/Files/BinarySpanReader.h"

#include "Core/Public/Diagnostics/Error.h"

namespace Files
{
	BinarySpanReader::BinarySpanReader(std::span<const std::uint8_t> bytes) noexcept :
		m_bytes(bytes)
	{
	}

	std::span<const std::uint8_t> BinarySpanReader::ReadArrayBytes(std::size_t count, std::size_t elementSize)
	{
		if (elementSize != 0 && count > m_bytes.size() / elementSize)
		{
			throw Diagnostics::Error("Unexpected end of binary data.");
		}

		const std::size_t byteCount = count * elementSize;
		const std::span<const std::uint8_t> bytes = m_bytes.first(byteCount);
		m_bytes = m_bytes.subspan(byteCount);
		return bytes;
	}

	std::span<const std::uint8_t> BinarySpanReader::ReadBytes(std::size_t byteCount)
	{
		return ReadArrayBytes(byteCount, 1);
	}

	std::string BinarySpanReader::ReadString(std::size_t byteCount)
	{
		const std::span<const std::uint8_t> bytes = ReadBytes(byteCount);
		return bytes.empty() ? std::string{} : std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size());
	}
}
