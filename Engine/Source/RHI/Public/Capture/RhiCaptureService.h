#pragma once

#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct RhiTextureCaptureRequest final
{
	RhiResourceHandle Resource = {};
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	PixelFormat SourceFormat = PixelFormat::Unknown;
	RhiResourceState SourceState = RhiResourceState::Common;
	std::uint64_t FrameId = 0;
};

struct RhiCaptureResult final
{
	bool bSucceeded = false;
	std::uint64_t FrameId = 0;
	std::string FailureReason;

	explicit operator bool() const noexcept { return bSucceeded; }
};

struct RhiCaptureReadback final
{
	RhiCaptureResult Result;
	std::vector<std::byte> Pixels;
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	std::uint32_t RowPitch = 0;
	PixelFormat Format = PixelFormat::Unknown;
};

class RhiTextureReadback
{
public:
	virtual ~RhiTextureReadback() noexcept = default;
	virtual bool TryTake(RhiCaptureReadback& readback) noexcept = 0;
};

class SPARKLE_RHI_API RhiCaptureService
{
public:
	virtual ~RhiCaptureService() noexcept = default;
	RhiCaptureService(const RhiCaptureService&) = delete;
	RhiCaptureService& operator=(const RhiCaptureService&) = delete;
	RhiCaptureService(RhiCaptureService&&) = delete;
	RhiCaptureService& operator=(RhiCaptureService&&) = delete;

	// Retain the readback on the render owner and release it before the device.
	virtual std::unique_ptr<RhiTextureReadback> BeginTextureReadback(const RhiTextureCaptureRequest& request) noexcept = 0;

protected:
	RhiCaptureService() noexcept = default;
};
