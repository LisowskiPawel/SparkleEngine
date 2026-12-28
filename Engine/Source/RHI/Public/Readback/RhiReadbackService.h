// Copies GPU textures back to the CPU without stalling either of them.

#pragma once

#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class GpuMemoryAllocator;
class RhiCommandListExecutor;
struct GpuAllocationRecord;
struct RhiCapabilities;

struct RhiTextureReadbackRequest final
{
	RhiResourceHandle Resource = {};
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	PixelFormat SourceFormat = PixelFormat::Unknown;
	RhiResourceState SourceState = RhiResourceState::Common;
	std::uint64_t FrameId = 0;
};

struct RhiTextureReadbackResult final
{
	bool bSucceeded = false;
	std::uint64_t FrameId = 0;
	std::string FailureReason;
	std::vector<std::byte> Pixels;
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	std::uint32_t RowPitch = 0;
	PixelFormat Format = PixelFormat::Unknown;
};

// One texture copy on its way from the GPU to the CPU.
class SPARKLE_RHI_API RhiTextureReadback final
{
public:
	~RhiTextureReadback() noexcept;
	RhiTextureReadback(const RhiTextureReadback&) = delete;
	RhiTextureReadback& operator=(const RhiTextureReadback&) = delete;
	RhiTextureReadback(RhiTextureReadback&&) = delete;
	RhiTextureReadback& operator=(RhiTextureReadback&&) = delete;

	// False until the GPU has finished the copy. The readback is spent once this returns true.
	bool TryTake(RhiTextureReadbackResult& readback) noexcept;

private:
	friend class RhiReadbackService;

	// layout carries the frame, extent, row pitch and format of the pixels TryTake returns.
	RhiTextureReadback(
		const RhiCommandListExecutor& commandListExecutor,
		GpuMemoryAllocator& memoryAllocator,
		std::unique_ptr<GpuAllocationRecord> buffer,
		std::uint32_t bufferRowPitch,
		RhiTextureReadbackResult layout) noexcept;

	const RhiCommandListExecutor& m_commandListExecutor;
	GpuMemoryAllocator& m_memoryAllocator;
	std::unique_ptr<GpuAllocationRecord> m_buffer;
	const std::uint32_t m_bufferRowPitch;
	RhiSubmissionToken m_submission;
	RhiTextureReadbackResult m_output;
};

class SPARKLE_RHI_API RhiReadbackService final
{
public:
	RhiReadbackService(RhiCommandListExecutor& commandListExecutor, GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept;
	~RhiReadbackService() noexcept;
	RhiReadbackService(const RhiReadbackService&) = delete;
	RhiReadbackService& operator=(const RhiReadbackService&) = delete;
	RhiReadbackService(RhiReadbackService&&) = delete;
	RhiReadbackService& operator=(RhiReadbackService&&) = delete;

	// Null when the request cannot be read back. Retain the readback on the render owner and release it before the device.
	std::unique_ptr<RhiTextureReadback> BeginTextureReadback(const RhiTextureReadbackRequest& request) noexcept;

private:
	RhiSubmissionToken SubmitTextureCopy(const RhiTextureReadbackRequest& request, const RhiTextureReadback& readback) noexcept;

	RhiCommandListExecutor& m_commandListExecutor;
	GpuMemoryAllocator& m_memoryAllocator;
	const RhiCapabilities& m_capabilities;
};
