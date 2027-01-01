// A GPU table that lives across frames and is sent only the elements that changed since the last frame.

#pragma once

#include "Resources/OwnedStructuredBuffer.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

class PersistentStructuredBuffer final
{
public:
	// An empty payload keeps one zeroed element, so the table can always be bound.
	void Update(RhiResourceAllocator& resources, std::span<const std::byte> payload, std::uint32_t strideInBytes, std::wstring_view debugName);

	const StructuredBufferView& GetView() const noexcept
	{
		auto& view = m_buffer.GetView();
		return view;
	}

private:
	void Grow(RhiResourceAllocator& resources, std::span<const std::byte> payload, std::uint32_t strideInBytes, std::wstring_view debugName);
	void WriteChangedElements(std::span<const std::byte> payload);

	OwnedStructuredBuffer m_buffer;

	// What the GPU buffer holds, kept to find the elements a frame changed.
	std::vector<std::byte> m_contents;
};
