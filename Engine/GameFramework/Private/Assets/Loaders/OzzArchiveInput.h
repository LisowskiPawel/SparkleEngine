#pragma once

#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Diagnostics/Error.h"

#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>

#include <algorithm>
#include <cstring>

namespace Assets
{
	// Ozz expects a complete archive. Admit the pinned SDK layout and its
	// allocation sizes before deserializing directly from the mapped bytes.
	class OzzArchiveInput final : public ozz::io::Stream
	{
	public:
		explicit OzzArchiveInput(std::span<const std::uint8_t> bytes) :
		    m_bytes(bytes)
		{
		}

		bool opened() const override { return true; }

		std::size_t Write(const void*, std::size_t) override { return 0; }

		int Tell() const override { return static_cast<int>(m_offset); }

		std::size_t Size() const override { return m_bytes.size(); }

		std::size_t Read(void* buffer, std::size_t size) override
		{
			const auto available = (std::min) (size, m_bytes.size() - m_offset);
			if (available > 0)
			{
				std::memcpy(buffer, m_bytes.data() + m_offset, available);
				m_offset += available;
			}
			return available;
		}

		int Seek(int offset, Origin origin) override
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

	private:
		std::span<const std::uint8_t> m_bytes;
		std::size_t m_offset = 0;
	};

	template <typename T, std::uint32_t Schema> void CheckOzzArchiveHeader(Files::BinarySpanReader& reader)
	{
		using Tag = ozz::io::internal::Tag<const T>;
		static_assert(ozz::io::internal::Version<const T>::kValue == Schema, "Update cooked Ozz archive admission for the SDK schema.");
		const auto endian = reader.Read<std::uint8_t>();
		const auto tag = reader.ReadBytes(Tag::kTagLength);
		const auto sdkVersion = reader.Read<std::uint32_t>();
		const bool bLittleEndian = endian == ozz::kLittleEndian;
		const bool bMatchesTag = bLittleEndian && std::memcmp(tag.data(), Tag::Get(), tag.size()) == 0;
		if (!bMatchesTag || sdkVersion != Schema)
		{
			throw Diagnostics::Error("Invalid cooked Ozz archive header; recook the asset.");
		}
	}
}
