// Copies GPU textures back to the CPU without stalling either of them.

#include "RHI/Public/Readback/RhiReadbackService.h"

#include "Core/Public/Math/MathUtils.h"
#include "Formats/PixelFormatLayout.h"
#include "Memory/GpuMemoryAllocator.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Commands/RhiCommandListExecutor.h"
#include "RHI/Public/Core/RhiCapabilities.h"

#include <algorithm>
#include <cstring>
#include <utility>

static bool IsReadbackFormat(PixelFormat format) noexcept
{
	constexpr PixelFormat readable[]{
		PixelFormat::R32G32B32A32_Float,
		PixelFormat::R32_Float,
		PixelFormat::R16G16B16A16_Float,
		PixelFormat::R8G8B8A8_UNorm,
		PixelFormat::R8G8B8A8_UNorm_Srgb,
		PixelFormat::B8G8R8A8_UNorm,
		PixelFormat::B8G8R8A8_UNorm_Srgb};

	const bool bReadbackFormat = std::ranges::find(readable, format) != std::end(readable);
	return bReadbackFormat;
}

RhiTextureReadback::RhiTextureReadback(
	const RhiCommandListExecutor& commandListExecutor,
	GpuMemoryAllocator& memoryAllocator,
	std::unique_ptr<GpuAllocationRecord> buffer,
	std::uint32_t bufferRowPitch,
	RhiTextureReadbackResult layout) noexcept :
	m_commandListExecutor(commandListExecutor),
	m_memoryAllocator(memoryAllocator),
	m_buffer(std::move(buffer)),
	m_bufferRowPitch(bufferRowPitch),
	m_output(std::move(layout))
{
}

RhiTextureReadback::~RhiTextureReadback() noexcept
{
	m_memoryAllocator.QueueDestroyResource(std::move(m_buffer));
}

bool RhiTextureReadback::TryTake(RhiTextureReadbackResult& readback) noexcept
{
	const bool bIsSubmissionComplete = m_commandListExecutor.IsSubmissionComplete(m_submission);
	if (!bIsSubmissionComplete)
	{
		return false;
	}

	const std::span<const std::byte> source = m_memoryAllocator.ReadBuffer(*m_buffer);
	const bool bSourceEmpty = source.empty();
	if (bSourceEmpty)
	{
		readback = {.FrameId = m_output.FrameId, .FailureReason = "Texture readback memory could not be read."};
		return true;
	}

	m_output.Pixels.resize(static_cast<std::size_t>(m_output.RowPitch) * m_output.Height);
	for (std::size_t row = 0; row < m_output.Height; ++row)
	{
		std::memcpy(m_output.Pixels.data() + row * m_output.RowPitch, source.data() + row * m_bufferRowPitch, m_output.RowPitch);
	}

	m_output.bSucceeded = true;
	readback = std::move(m_output);

	return true;
}

RhiReadbackService::RhiReadbackService(RhiCommandListExecutor& commandListExecutor, GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	m_commandListExecutor(commandListExecutor),
	m_memoryAllocator(memoryAllocator),
	m_capabilities(capabilities)
{
}

RhiReadbackService::~RhiReadbackService() noexcept = default;

std::unique_ptr<RhiTextureReadback> RhiReadbackService::BeginTextureReadback(const RhiTextureReadbackRequest& request) noexcept
{
	const bool bHasExtent = request.Width != 0 && request.Height != 0;
	const std::uint64_t rowSize = std::uint64_t{request.Width} * PixelFormatBytesPerTexel(request.SourceFormat);
	const std::uint64_t bufferRowPitch = MathUtils::AlignUp(rowSize, std::uint64_t{m_capabilities.TextureRowPitchAlignment});
	const bool bReadableTexture = request.Resource && IsReadbackFormat(request.SourceFormat);
	const bool bReadable = bReadableTexture && std::in_range<std::uint32_t>(bufferRowPitch);
	const bool bInvalidSource = !bHasExtent || !bReadable;
	if (bInvalidSource)
	{
		return {};
	}

	std::unique_ptr<GpuAllocationRecord> buffer = m_memoryAllocator.CreateHostBuffer(GpuHostBufferKind::Readback, bufferRowPitch * request.Height, L"TextureReadback");
	const bool bMissingBuffer = buffer == nullptr;
	if (bMissingBuffer)
	{
		return {};
	}

	RhiTextureReadbackResult layout{.FrameId = request.FrameId, .Width = request.Width, .Height = request.Height, .RowPitch = static_cast<std::uint32_t>(rowSize), .Format = request.SourceFormat};
	std::unique_ptr<RhiTextureReadback> readback(new RhiTextureReadback(m_commandListExecutor, m_memoryAllocator, std::move(buffer), static_cast<std::uint32_t>(bufferRowPitch), std::move(layout)));
	readback->m_submission = SubmitTextureCopy(request, *readback);
	const bool bSubmitted = readback->m_submission.IsValid();
	if (!bSubmitted)
	{
		return {};
	}

	return readback;
}

RhiSubmissionToken RhiReadbackService::SubmitTextureCopy(const RhiTextureReadbackRequest& request, const RhiTextureReadback& readback) noexcept
{
	RhiCommandRecordingLease lease = m_commandListExecutor.AcquireCommandRecordingLease(RhiQueueType::Graphics);
	RhiCommandList& commandList = lease.GetCommandList();
	const RhiTextureBufferLayout layout{.Width = request.Width, .Height = request.Height, .RowPitchInBytes = readback.m_bufferRowPitch, .Format = request.SourceFormat};
	commandList.TransitionResource(request.Resource, request.SourceState, RhiResourceState::CopySource);
	commandList.CopyTextureToBuffer(readback.m_buffer->Handle, request.Resource, layout);
	commandList.TransitionResource(request.Resource, RhiResourceState::CopySource, request.SourceState);

	auto submitTextureCopy = m_commandListExecutor.SubmitCommandRecordingBatch(std::span(&lease, 1));
	return submitTextureCopy;
}
