#include "PCH.h"

#include "D3D12/Commands/D3D12RecordingUploadPage.h"

#include "Core/Public/Math/MathUtils.h"
#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"

#include <algorithm>
#include <cassert>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <utility>

struct D3D12RecordingUploadPage::Page final
{
	std::unique_ptr<D3D12GpuAllocationRecord> Allocation;
	RhiGpuVirtualAddress GpuBase = 0;
	std::uint64_t CapacityInBytes = 0;
};

D3D12RecordingUploadPage::D3D12RecordingUploadPage() noexcept = default;

D3D12RecordingUploadPage::~D3D12RecordingUploadPage() noexcept = default;

void D3D12RecordingUploadPage::Initialize(D3D12Rhi& rhi, std::uint64_t capacityInBytes, const wchar_t* debugName, const std::thread::id& recordingThread)
{
	assert(capacityInBytes != 0);
	assert(m_pages.empty());
	m_memoryAllocator = &rhi.GetMemoryAllocator();
	m_recordingThread = &recordingThread;
	m_capacityInBytes = capacityInBytes;
	AddPage(capacityInBytes, debugName);
}

void D3D12RecordingUploadPage::AddPage(std::uint64_t capacityInBytes, const wchar_t* debugName)
{
	auto allocation = m_memoryAllocator->CreateRecordingUploadPage(capacityInBytes, debugName);
	if (!allocation)
	{
		throw std::runtime_error("Failed to allocate a D3D12 command-recording upload page.");
	}

	D3D12_RANGE readRange{0, 0};
	const HRESULT mapResult = allocation->Resource->Map(0, &readRange, &allocation->CpuMappedAddress);
	if (FAILED(mapResult))
	{
		throw std::runtime_error("Failed to map a D3D12 command-recording upload page.");
	}

	allocation->bIsMapped = true;
	const auto base = allocation->Resource->GetGPUVirtualAddress();
	m_pages.push_back({std::move(allocation), base, capacityInBytes});
}

RhiGpuVirtualAddress D3D12RecordingUploadPage::AllocateAndCopy(const void* data, std::uint32_t sizeInBytes)
{
	assert(data != nullptr);
	assert(sizeInBytes != 0);
	assert(m_recordingThread != nullptr && *m_recordingThread == std::this_thread::get_id());

	constexpr std::uint64_t alignment = 256;
	const auto alignedSize = MathUtils::AlignUp(static_cast<std::uint64_t>(sizeInBytes), alignment);
	const auto alignedOffset = m_cursor.FindRange(m_pages.size(), alignedSize, alignment,
		[this](std::size_t index) { return m_pages[index].CapacityInBytes; });
	if (m_cursor.PageIndex == m_pages.size())
	{
		AddPage((std::max)(m_capacityInBytes, alignedSize), m_pages.front().Allocation->DebugName.c_str());
	}

	Page& page = m_pages[m_cursor.PageIndex];
	std::memcpy(static_cast<std::uint8_t*>(page.Allocation->CpuMappedAddress) + alignedOffset, data, sizeInBytes);
	m_cursor.UsedBytes = alignedOffset + alignedSize;
	return page.GpuBase + alignedOffset;
}
