// Places the small buffers a command list uploads while it records into pages that are reused once its slot is reset.

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

class GpuMemoryAllocator;
struct GpuAllocationRecord;

class RecordingUploadAllocator final
{
public:
	struct Upload final
	{
		const GpuAllocationRecord& Page;
		std::uint64_t OffsetInBytes = 0;
	};

	RecordingUploadAllocator(GpuMemoryAllocator& memoryAllocator, std::uint64_t alignmentInBytes, std::wstring debugName) noexcept;
	~RecordingUploadAllocator() noexcept;

	RecordingUploadAllocator(const RecordingUploadAllocator&) = delete;
	RecordingUploadAllocator& operator=(const RecordingUploadAllocator&) = delete;

	// The copy stays readable until the slot is reset. Fatal when the memory cannot be had.
	Upload AllocateAndCopy(std::span<const std::byte> bytes) noexcept;

	// Every page is free again. The slot calls this only after the GPU has finished the commands that read them.
	void Reset() noexcept;

private:
	void AddPage(std::uint64_t capacityInBytes) noexcept;

	GpuMemoryAllocator& m_memoryAllocator;
	const std::uint64_t m_alignmentInBytes;
	const std::wstring m_debugName;
	std::vector<std::unique_ptr<GpuAllocationRecord>> m_pages;
	std::size_t m_pageIndex = 0;
	std::uint64_t m_usedBytes = 0;
};
