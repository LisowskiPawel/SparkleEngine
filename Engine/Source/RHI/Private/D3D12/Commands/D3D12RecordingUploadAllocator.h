#pragma once

#include "Commands/RecordingUploadCursor.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class D3D12GpuMemoryAllocator;

class D3D12RecordingUploadAllocator final
{
public:
	D3D12RecordingUploadAllocator(D3D12GpuMemoryAllocator& memoryAllocator, std::uint64_t capacityInBytes, std::wstring debugName);
	~D3D12RecordingUploadAllocator() noexcept = default;
	D3D12RecordingUploadAllocator(const D3D12RecordingUploadAllocator&) = delete;
	D3D12RecordingUploadAllocator& operator=(const D3D12RecordingUploadAllocator&) = delete;
	D3D12RecordingUploadAllocator(D3D12RecordingUploadAllocator&&) = delete;
	D3D12RecordingUploadAllocator& operator=(D3D12RecordingUploadAllocator&&) = delete;

	void Reset() noexcept { m_cursor = {}; }

	RhiGpuVirtualAddress AllocateAndCopy(const void* data, std::uint32_t sizeInBytes);

private:
	struct Page final
	{
		std::unique_ptr<D3D12GpuAllocationRecord> Allocation;
		RhiGpuVirtualAddress GpuBase = 0;
		std::uint64_t CapacityInBytes = 0;
	};

	void AddPage(std::uint64_t capacityInBytes);

	D3D12GpuMemoryAllocator& m_memoryAllocator;
	const std::uint64_t m_capacityInBytes;
	const std::wstring m_debugName;
	std::vector<Page> m_pages;
	RecordingUploadCursor m_cursor;
};
