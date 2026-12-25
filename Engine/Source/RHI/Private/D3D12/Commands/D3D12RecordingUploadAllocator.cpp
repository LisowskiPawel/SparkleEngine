#include "PCH.h"
#include "D3D12/Commands/D3D12RecordingUploadAllocator.h"

#include "Core/Public/Math/MathUtils.h"
#include "D3D12/D3DX12Includes.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"

#include <algorithm>
#include <cassert>
#include <cstring>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12RecordingUploadLogger, "RHI.D3D12.Commands");

D3D12RecordingUploadAllocator::D3D12RecordingUploadAllocator(D3D12GpuMemoryAllocator& memoryAllocator, std::uint64_t capacityInBytes, std::wstring debugName) :
	m_memoryAllocator(memoryAllocator),
	m_capacityInBytes(capacityInBytes),
	m_debugName(std::move(debugName))
{
	AddPage(capacityInBytes);
}

void D3D12RecordingUploadAllocator::AddPage(std::uint64_t capacityInBytes)
{
	constexpr bool bRecordingSlotOwned = true;
	const auto desc = CD3DX12_RESOURCE_DESC::Buffer(capacityInBytes);
	auto allocation = m_memoryAllocator.CreateResource(desc, D3D12_RESOURCE_STATE_GENERIC_READ, RhiMemoryResidencyClass::HostUpload, m_debugName, bRecordingSlotOwned);
	const D3D12_RANGE readRange{0, 0};
	if (!allocation || FAILED(allocation->Resource->Map(0, &readRange, &allocation->CpuMappedAddress)))
	{
		Diagnostics::Fatal(g_d3d12RecordingUploadLogger, __FILE__, __LINE__, "Failed to allocate a mapped D3D12 command-recording upload page.");
	}

	const auto base = allocation->Resource->GetGPUVirtualAddress();
	m_pages.push_back({std::move(allocation), base, capacityInBytes});
}

RhiGpuVirtualAddress D3D12RecordingUploadAllocator::AllocateAndCopy(const void* data, std::uint32_t sizeInBytes)
{
	assert(data != nullptr && sizeInBytes != 0);

	constexpr std::uint64_t alignment = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;
	const auto alignedSize = MathUtils::AlignUp(static_cast<std::uint64_t>(sizeInBytes), alignment);
	const auto alignedOffset = m_cursor.FindRange(m_pages.size(), alignedSize, alignment, [this](std::size_t index) { return m_pages[index].CapacityInBytes; });
	if (m_cursor.PageIndex == m_pages.size())
	{
		AddPage((std::max)(m_capacityInBytes, alignedSize));
	}

	Page& page = m_pages[m_cursor.PageIndex];
	std::memcpy(static_cast<std::uint8_t*>(page.Allocation->CpuMappedAddress) + alignedOffset, data, sizeInBytes);
	m_cursor.UsedBytes = alignedOffset + alignedSize;
	return page.GpuBase + alignedOffset;
}
