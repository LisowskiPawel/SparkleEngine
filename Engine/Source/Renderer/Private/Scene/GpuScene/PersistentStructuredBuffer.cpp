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

void PersistentStructuredBuffer::Update(RhiResourceService& resources, std::span<const std::byte> payload, std::uint32_t strideInBytes, std::wstring_view debugName)
{
	assert(strideInBytes != 0u && strideInBytes <= kZeroedElement.size() && payload.size_bytes() % strideInBytes == 0u);
	if (payload.empty())
	{
		payload = std::span(kZeroedElement).first(strideInBytes);
	}

	if (!m_buffer || m_buffer.GetView().StrideInBytes != strideInBytes || payload.size_bytes() > m_contents.size())
	{
		Grow(resources, payload, strideInBytes, debugName);
		return;
	}
	WriteChangedElements(payload);
}

void PersistentStructuredBuffer::Grow(RhiResourceService& resources, std::span<const std::byte> payload, std::uint32_t strideInBytes, std::wstring_view debugName)
{
	// Doubling the capacity keeps a growing scene from replacing the buffer every frame.
	const std::size_t elementCapacity = std::bit_ceil(payload.size_bytes() / strideInBytes);
	std::vector<std::byte> contents(elementCapacity * strideInBytes);
	std::ranges::copy(payload, contents.begin());
	OwnedStructuredBuffer replacement(resources, contents, strideInBytes, debugName);
	if (!replacement)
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
		if (std::memcmp(m_contents.data() + begin, payload.data() + begin, stride) == 0)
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
		if (!m_buffer.Write(begin, changed))
		{
			Diagnostics::Fatal(g_persistentStructuredBufferLogger, __FILE__, __LINE__, "Persistent structured-buffer update failed.");
		}
		std::memcpy(m_contents.data() + begin, changed.data(), changed.size());
		begin = end;
	}
}
