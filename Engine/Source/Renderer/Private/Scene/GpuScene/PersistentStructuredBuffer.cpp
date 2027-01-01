// A GPU table that lives across frames and is sent only the elements that changed since the last frame.

#include "Scene/GpuScene/PersistentStructuredBuffer.h"

#include "Core/Public/Diagnostics/Verify.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstring>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_persistentStructuredBufferLogger, "Renderer.PersistentStructuredBuffer");

static constexpr std::array<std::byte, 256> kZeroedElement{};

void PersistentStructuredBuffer::Update(RhiResourceAllocator& resources, std::span<const std::byte> payload, std::uint32_t strideInBytes, std::wstring_view debugName)
{
	const bool bValidStride = strideInBytes != 0u && strideInBytes <= kZeroedElement.size();
	assert(bValidStride && payload.size_bytes() % strideInBytes == 0u);
	const bool bPayloadEmpty = payload.empty();
	if (bPayloadEmpty)
	{
		payload = std::span(kZeroedElement).first(strideInBytes);
	}

	const bool bNeedsNewLayout = !m_buffer || m_buffer.GetView().StrideInBytes != strideInBytes;
	const bool bResizeRequired = bNeedsNewLayout || payload.size_bytes() > m_contents.size();
	if (bResizeRequired)
	{
		Grow(resources, payload, strideInBytes, debugName);
		return;
	}

	WriteChangedElements(payload);
}

void PersistentStructuredBuffer::Grow(RhiResourceAllocator& resources, std::span<const std::byte> payload, std::uint32_t strideInBytes, std::wstring_view debugName)
{
	// Doubling the capacity keeps a growing scene from replacing the buffer every frame.
	const std::size_t elementCapacity = std::bit_ceil(payload.size_bytes() / strideInBytes);
	std::vector<std::byte> contents(elementCapacity * strideInBytes);
	std::ranges::copy(payload, contents.begin());
	OwnedStructuredBuffer replacement(resources, contents, strideInBytes, debugName);
	const bool bHasReplacement = static_cast<bool>(replacement);
	if (!bHasReplacement)
	{
		Diagnostics::Fatal(g_persistentStructuredBufferLogger, __FILE__, __LINE__, "Persistent structured-buffer allocation or upload failed.");
	}

	// The replaced buffer is released only after the frames that still read it have finished on the GPU.
	m_buffer = std::move(replacement);
	m_contents = std::move(contents);
}

void PersistentStructuredBuffer::WriteChangedElements(std::span<const std::byte> payload)
{
	const std::size_t stride = m_buffer.GetView().StrideInBytes;
	for (std::size_t begin = 0u; begin < payload.size_bytes();)
	{
		const bool bMissingMemcmp = std::memcmp(m_contents.data() + begin, payload.data() + begin, stride) == 0;
		if (bMissingMemcmp)
		{
			begin += stride;
			continue;
		}

		std::size_t end = begin + stride;
		while (end < payload.size_bytes() && std::memcmp(m_contents.data() + end, payload.data() + end, stride) != 0)
		{
			end += stride;
		}

		const std::span<const std::byte> changed = payload.subspan(begin, end - begin);
		const bool bWrite = m_buffer.Write(begin, changed);
		if (!bWrite)
		{
			Diagnostics::Fatal(g_persistentStructuredBufferLogger, __FILE__, __LINE__, "Persistent structured-buffer update failed.");
		}

		auto* const changedData = changed.data();
		const auto changedSize = changed.size();
		std::memcpy(m_contents.data() + begin, changedData, changedSize);
		begin = end;
	}
}
