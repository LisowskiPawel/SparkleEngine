// A GPU table the renderer fills from the CPU and releases with its owner.

#pragma once

#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

class RhiResourceAllocator;

struct StructuredBufferView final
{
	RhiOwnedResourceHandle Resource = {};
	std::uint64_t SizeInBytes = 0;
	std::uint32_t StrideInBytes = 0;
};

class OwnedStructuredBuffer final
{
public:
	OwnedStructuredBuffer() noexcept = default;

	// Holds no table when the GPU memory for it cannot be had.
	OwnedStructuredBuffer(RhiResourceAllocator& resources, std::span<const std::byte> contents, std::uint32_t strideInBytes, std::wstring_view debugName);
	~OwnedStructuredBuffer() noexcept;

	OwnedStructuredBuffer(const OwnedStructuredBuffer&) = delete;
	OwnedStructuredBuffer& operator=(const OwnedStructuredBuffer&) = delete;
	OwnedStructuredBuffer(OwnedStructuredBuffer&& other) noexcept;
	OwnedStructuredBuffer& operator=(OwnedStructuredBuffer&& other) noexcept;

	explicit operator bool() const noexcept
	{
		const bool bHasResource = static_cast<bool>(m_view.Resource);
		return bHasResource;
	}

	const StructuredBufferView& GetView() const noexcept { return m_view; }

	bool Write(std::size_t offsetInBytes, std::span<const std::byte> contents) noexcept;

private:
	RhiResourceAllocator* m_resources = nullptr;
	StructuredBufferView m_view;
};
