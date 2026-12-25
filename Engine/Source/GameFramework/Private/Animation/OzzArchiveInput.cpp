// Lets the animation runtime deserialize its data straight from loaded asset bytes.

#include "PCH.h"
#include "Animation/OzzArchiveInput.h"

#include "Core/Public/Diagnostics/Error.h"

#include <ozz/base/endianness.h>

#include <algorithm>
#include <cstring>

OzzArchiveInput::OzzArchiveInput(std::span<const std::uint8_t> bytes) :
    m_bytes(bytes)
{
}

bool OzzArchiveInput::opened() const
{
	return true;
}

std::size_t OzzArchiveInput::Read(void* buffer, std::size_t size)
{
	const auto available = (std::min) (size, m_bytes.size() - m_offset);
	if (available > 0)
	{
		std::memcpy(buffer, m_bytes.data() + m_offset, available);
		m_offset += available;
	}
	return available;
}

std::size_t OzzArchiveInput::Write(const void*, std::size_t)
{
	return 0;
}

int OzzArchiveInput::Seek(int offset, Origin origin)
{
	const auto base = origin == kSet ? 0 : (origin == kCurrent ? m_offset : m_bytes.size());
	const auto position = static_cast<std::int64_t>(base) + offset;
	if (position < 0 || static_cast<std::uint64_t>(position) > m_bytes.size())
	{
		return -1;
	}

	m_offset = static_cast<std::size_t>(position);
	return 0;
}

int OzzArchiveInput::Tell() const
{
	return static_cast<int>(m_offset);
}

std::size_t OzzArchiveInput::Size() const
{
	return m_bytes.size();
}

void RequireOzzArchiveHeader(Files::BinarySpanReader& reader, std::string_view tag, std::uint32_t schema)
{
	const auto endian = reader.Read<std::uint8_t>();
	const auto archivedTag = reader.ReadBytes(tag.size());
	const auto archivedSchema = reader.Read<std::uint32_t>();
	const bool bMatchesTag = endian == ozz::kLittleEndian && std::memcmp(archivedTag.data(), tag.data(), tag.size()) == 0;
	if (!bMatchesTag || archivedSchema != schema)
	{
		throw Diagnostics::Error("Invalid cooked Ozz archive header; recook the asset.");
	}
}
