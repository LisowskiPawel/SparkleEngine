#include "Core/Public/Files/BinarySpanReader.h"

namespace Files
{
	BinarySpanReader::BinarySpanReader(std::span<const std::uint8_t> bytes) noexcept :
	    m_bytes(bytes)
	{
	}

	bool BinarySpanReader::ReadArrayBytes(std::size_t count, std::size_t elementSize, std::span<const std::uint8_t>& outBytes, std::string& outErrorMessage)
	{
		if (!CanReadArray(count, elementSize))
		{
			outErrorMessage = "Unexpected end of binary array data";
			return false;
		}
		return ReadBytes(count * elementSize, outBytes, outErrorMessage);
	}

	bool BinarySpanReader::ReadBytes(std::size_t byteCount, std::span<const std::uint8_t>& outBytes, std::string& outErrorMessage)
	{
		if (!CanRead(byteCount))
		{
			outErrorMessage = "Unexpected end of binary byte payload";
			return false;
		}

		outBytes = m_bytes.subspan(m_offset, byteCount);
		m_offset += byteCount;
		return true;
	}

	bool BinarySpanReader::ReadString(std::size_t byteCount, std::string& outValue, std::string& outErrorMessage)
	{
		std::span<const std::uint8_t> bytes;
		if (!ReadBytes(byteCount, bytes, outErrorMessage))
		{
			return false;
		}
		const char* text = bytes.empty() ? "" : reinterpret_cast<const char*>(bytes.data());
		outValue.assign(text, byteCount);
		return true;
	}
}
