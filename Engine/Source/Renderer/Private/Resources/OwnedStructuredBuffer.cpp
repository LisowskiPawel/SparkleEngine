// A GPU table the renderer fills from the CPU and releases with its owner.

#include "PCH.h"
#include "Resources/OwnedStructuredBuffer.h"

#include "RHI/Public/Resources/RhiResourceAllocator.h"

#include <utility>

OwnedStructuredBuffer::OwnedStructuredBuffer(RhiResourceAllocator& resources, std::span<const std::byte> contents, std::uint32_t strideInBytes, std::wstring_view debugName) :
	m_resources(&resources),
	m_view{.SizeInBytes = contents.size(), .StrideInBytes = strideInBytes}
{
	const RhiBufferResourceDesc desc{.SizeInBytes = contents.size(), .StrideInBytes = strideInBytes, .Kind = RhiBufferKind::Structured};
	auto* const contentsData = contents.data();
	m_view.Resource = resources.CreateHostUploadBuffer(desc, contentsData, debugName);
}

OwnedStructuredBuffer::~OwnedStructuredBuffer() noexcept
{
	const bool bHasResource = static_cast<bool>(m_view.Resource);
	if (bHasResource)
	{
		m_resources->ReleaseOwnedResource(m_view.Resource);
	}
}

OwnedStructuredBuffer::OwnedStructuredBuffer(OwnedStructuredBuffer&& other) noexcept :
	m_resources(other.m_resources),
	m_view(std::exchange(other.m_view, {}))
{
}

OwnedStructuredBuffer& OwnedStructuredBuffer::operator=(OwnedStructuredBuffer&& other) noexcept
{
	std::swap(m_resources, other.m_resources);
	std::swap(m_view, other.m_view);
	return *this;
}

bool OwnedStructuredBuffer::Write(std::size_t offsetInBytes, std::span<const std::byte> contents) noexcept
{
	const bool bWrite = m_view.Resource && m_resources->WriteBufferResource(m_view.Resource, offsetInBytes, contents.data(), contents.size());
	return bWrite;
}
