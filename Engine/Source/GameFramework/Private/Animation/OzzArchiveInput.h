// Lets the animation runtime deserialize its data straight from loaded asset bytes.

#pragma once

#include "Core/Public/Files/BinarySpanReader.h"

#include <ozz/base/io/stream.h>

#include <cstdint>
#include <span>
#include <string_view>

// Ozz expects a complete archive: admit its sizes before deserializing from this stream.
class OzzArchiveInput final : public ozz::io::Stream
{
public:
	explicit OzzArchiveInput(std::span<const std::uint8_t> bytes);

	bool opened() const override;
	std::size_t Read(void* buffer, std::size_t size) override;
	std::size_t Write(const void* buffer, std::size_t size) override;
	int Seek(int offset, Origin origin) override;
	int Tell() const override;
	std::size_t Size() const override;

private:
	std::span<const std::uint8_t> m_bytes;
	std::size_t m_offset = 0;
};

// Consumes the endianness, type tag and schema version an Ozz archive starts with. The tag includes its terminator.
void RequireOzzArchiveHeader(Files::BinarySpanReader& reader, std::string_view tag, std::uint32_t schema);
