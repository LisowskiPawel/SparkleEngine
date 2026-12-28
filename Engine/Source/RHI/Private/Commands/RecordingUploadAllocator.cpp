// Places the small buffers a command list uploads while it records into pages that are reused once its slot is reset.

#include "Commands/RecordingUploadAllocator.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Math/MathUtils.h"
#include "Memory/GpuMemoryAllocator.h"

#include <algorithm>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_recordingUploadLogger, "RHI.Commands");

static constexpr std::uint64_t kPageCapacityInBytes = 256 * 1024;

RecordingUploadAllocator::RecordingUploadAllocator(GpuMemoryAllocator& memoryAllocator, std::uint64_t alignmentInBytes, std::wstring debugName) noexcept :
	m_memoryAllocator(memoryAllocator),
	m_alignmentInBytes(alignmentInBytes),
	m_debugName(std::move(debugName))
{
}

RecordingUploadAllocator::~RecordingUploadAllocator() noexcept = default;

void RecordingUploadAllocator::Reset() noexcept
{
	m_pageIndex = 0;
	m_usedBytes = 0;
}

RecordingUploadAllocator::Upload RecordingUploadAllocator::AllocateAndCopy(std::span<const std::byte> bytes) noexcept
{
	// Every range is a whole number of alignment units, so the used byte count is always an aligned offset.
	const auto byteCount = bytes.size();
	const std::uint64_t alignedSize = MathUtils::AlignUp(byteCount, m_alignmentInBytes);
	while (m_pageIndex < m_pages.size() && alignedSize > m_pages[m_pageIndex]->CpuMemory.size() - m_usedBytes)
	{
		++m_pageIndex;
		m_usedBytes = 0;
	}

	const bool bPageIndexMatches = m_pageIndex == m_pages.size();
	if (bPageIndexMatches)
	{
		const std::uint64_t capacityInBytes = (std::max) (kPageCapacityInBytes, alignedSize);
		AddPage(capacityInBytes);
	}

	const Upload upload{.Page = *m_pages[m_pageIndex], .OffsetInBytes = m_usedBytes};
	m_usedBytes += alignedSize;

	const bool bWriteBuffer = m_memoryAllocator.WriteBuffer(upload.Page, upload.OffsetInBytes, bytes);
	if (!bWriteBuffer)
	{
		Diagnostics::Fatal(g_recordingUploadLogger, __FILE__, __LINE__, "Failed to write a command-recording upload page.");
	}

	return upload;
}

void RecordingUploadAllocator::AddPage(std::uint64_t capacityInBytes) noexcept
{
	std::unique_ptr<GpuAllocationRecord> page = m_memoryAllocator.CreateHostBuffer(GpuHostBufferKind::RecordingUpload, capacityInBytes, m_debugName);
	const bool bMissingPage = page == nullptr;
	if (bMissingPage)
	{
		Diagnostics::Fatal(g_recordingUploadLogger, __FILE__, __LINE__, "Failed to allocate a command-recording upload page.");
	}

	m_pages.push_back(std::move(page));
}
