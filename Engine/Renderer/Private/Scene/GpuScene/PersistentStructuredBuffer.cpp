#include "PCH.h"
#include "Scene/GpuScene/PersistentStructuredBuffer.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <algorithm>
#include <cassert>
#include <cstring>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_persistentStructuredBufferLogger, "Renderer.PersistentStructuredBuffer");

void PersistentStructuredBuffer::Update(RhiResourceService& resourceService, std::span<const std::byte> payload, std::uint32_t strideInBytes, std::wstring_view debugName)
{
	assert(strideInBytes != 0u && payload.size_bytes() % strideInBytes == 0u);
	if (payload.empty())
	{
		UpdateEmpty(resourceService, strideInBytes, debugName);
		return;
	}

	if (!m_buffer || m_buffer.GetStrideInBytes() != strideInBytes || payload.size_bytes() > m_shadow.size())
	{
		Grow(resourceService, payload, strideInBytes, debugName);
		return;
	}

	WriteDirtyRanges(payload);
}

RenderSceneGpuBufferBinding PersistentStructuredBuffer::GetBinding() const noexcept
{
	return RenderSceneGpuBufferBinding::FromBuffer(m_buffer);
}

void PersistentStructuredBuffer::Reset() noexcept
{
	m_buffer.Reset();
	m_shadow.clear();
}

void PersistentStructuredBuffer::Grow(RhiResourceService& resourceService, std::span<const std::byte> payload, std::uint32_t strideInBytes, std::wstring_view debugName)
{
	const std::size_t capacity = ResolveCapacity(payload.size_bytes(), strideInBytes);
	std::vector<std::byte> shadow(capacity);
	std::copy(payload.begin(), payload.end(), shadow.begin());
	OwnedStructuredBuffer replacement = OwnedStructuredBuffer::Upload(resourceService, shadow.data(), shadow.size(), strideInBytes, debugName);
	if (!replacement)
	{
		Diagnostics::Fatal(g_persistentStructuredBufferLogger, __FILE__, __LINE__, "Persistent structured-buffer allocation or upload failed.");
	}

	// ReleaseOwnedResource retires the replaced allocation against its recorded GPU submissions; growth never requires device idle.
	m_buffer = std::move(replacement);
	m_shadow = std::move(shadow);
}

void PersistentStructuredBuffer::UpdateEmpty(RhiResourceService& resourceService, std::uint32_t strideInBytes, std::wstring_view debugName)
{
	if (!m_buffer || m_buffer.GetStrideInBytes() != strideInBytes)
	{
		Grow(resourceService, {}, strideInBytes, debugName);
		return;
	}

	const auto firstNonZero = std::find_if(m_shadow.begin(), m_shadow.begin() + strideInBytes, [](std::byte value) { return value != std::byte{}; });
	if (firstNonZero == m_shadow.begin() + strideInBytes)
	{
		return;
	}

	std::vector<std::byte> zeroElement(strideInBytes);
	if (!m_buffer.Write(0u, zeroElement.data(), zeroElement.size()))
	{
		Diagnostics::Fatal(g_persistentStructuredBufferLogger, __FILE__, __LINE__, "Persistent structured-buffer zero-element update failed.");
	}
	std::copy(zeroElement.begin(), zeroElement.end(), m_shadow.begin());
}

void PersistentStructuredBuffer::WriteDirtyRanges(std::span<const std::byte> payload)
{
	const auto stride = m_buffer.GetStrideInBytes();
	const std::size_t elementCount = payload.size_bytes() / stride;
	std::size_t elementIndex = 0;
	while (elementIndex < elementCount)
	{
		const std::size_t elementOffset = elementIndex * stride;
		if (std::memcmp(m_shadow.data() + elementOffset, payload.data() + elementOffset, stride) == 0)
		{
			++elementIndex;
			continue;
		}

		const std::size_t firstDirtyElement = elementIndex;
		do
		{
			++elementIndex;
			if (elementIndex == elementCount)
			{
				break;
			}
			const std::size_t nextOffset = elementIndex * stride;
			if (std::memcmp(m_shadow.data() + nextOffset, payload.data() + nextOffset, stride) == 0)
			{
				break;
			}
		} while (true);

		const std::size_t dirtyOffset = firstDirtyElement * stride;
		const std::size_t dirtySize = (elementIndex - firstDirtyElement) * stride;
		if (!m_buffer.Write(dirtyOffset, payload.data() + dirtyOffset, dirtySize))
		{
			Diagnostics::Fatal(g_persistentStructuredBufferLogger, __FILE__, __LINE__, "Persistent structured-buffer dirty-range update failed.");
		}
		std::memcpy(m_shadow.data() + dirtyOffset, payload.data() + dirtyOffset, dirtySize);
	}
}

std::size_t PersistentStructuredBuffer::ResolveCapacity(std::size_t requestedSizeInBytes, std::uint32_t strideInBytes) noexcept
{
	std::size_t elementCapacity = requestedSizeInBytes / strideInBytes;
	std::size_t roundedCapacity = 1;
	while (roundedCapacity < elementCapacity)
	{
		roundedCapacity *= 2;
	}
	return roundedCapacity * strideInBytes;
}
