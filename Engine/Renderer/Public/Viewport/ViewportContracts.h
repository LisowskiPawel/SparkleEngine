#pragma once

#include "../RendererAPI.h"
#include "../Settings/EngineRenderingDisplayTypes.h"
#include "RenderViewMode.h"
#include "RHI/Public/Formats/PixelFormat.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

enum class RenderViewKind : std::uint8_t
{
	Game = 0,
	Scene = 1,
};

enum class RenderOutputFlags : std::uint16_t
{
	None = 0,
	FinalColorLdr = 1 << 0,
	SceneDepth = 1 << 1,
	Normals = 1 << 3,
	Radiance = 1 << 5,
};

SPARKLE_RENDERER_API RenderOutputFlags operator|(RenderOutputFlags lhs, RenderOutputFlags rhs) noexcept;
SPARKLE_RENDERER_API RenderOutputFlags operator&(RenderOutputFlags lhs, RenderOutputFlags rhs) noexcept;
SPARKLE_RENDERER_API RenderOutputFlags& operator|=(RenderOutputFlags& lhs, RenderOutputFlags rhs) noexcept;
SPARKLE_RENDERER_API bool HasAnyRenderOutputFlags(RenderOutputFlags flags, RenderOutputFlags test) noexcept;

struct SPARKLE_RENDERER_API RenderViewportExtent
{
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;

	bool IsValid() const noexcept;
	bool operator==(const RenderViewportExtent& other) const noexcept;
};

struct SPARKLE_RENDERER_API ViewportExposureOverrides final
{
	bool bOverrideMode = false;
	EngineExposureMode Mode = EngineExposureMode::Automatic;
	bool bOverrideMeteringMethod = false;
	EngineExposureMeteringMethod MeteringMethod = EngineExposureMeteringMethod::Histogram;
	bool bOverrideManualExposure = false;
	float ManualExposure = 1.0f;
	bool bOverrideCompensation = false;
	float Compensation = 0.0f;
	bool bOverrideTargetLuminance = false;
	float TargetLuminance = 0.18f;
	bool bOverrideMinimum = false;
	float Minimum = 0.000001f;
	bool bOverrideMaximum = false;
	float Maximum = 65536.0f;
	bool bOverrideAdaptationSpeedUp = false;
	float AdaptationSpeedUp = 3.0f;
	bool bOverrideAdaptationSpeedDown = false;
	float AdaptationSpeedDown = 1.0f;

	bool operator==(const ViewportExposureOverrides&) const noexcept = default;
};

struct SPARKLE_RENDERER_API RenderViewSelectionToken
{
	std::uint64_t Value = 0;

	explicit operator bool() const noexcept;
};

struct SPARKLE_RENDERER_API ViewportCaptureRequest
{
	RenderOutputFlags Output = RenderOutputFlags::FinalColorLdr;
	// Zero accepts the currently published frame. A non-zero value rejects a
	// capture if the requested render product has already advanced.
	std::uint64_t ExpectedFrameId = 0;
};

enum class ViewportCaptureStatus : std::uint8_t
{
	Unavailable = 0,
	Failed = 1,
	Succeeded = 2,
};

struct SPARKLE_RENDERER_API ViewportCaptureResult
{
	ViewportCaptureStatus Status = ViewportCaptureStatus::Failed;
	std::uint64_t FrameId = 0;
	std::string FailureReason;

	explicit operator bool() const noexcept;
};

struct SPARKLE_RENDERER_API ViewportCaptureId
{
	std::uint64_t Value = 0;

	explicit operator bool() const noexcept;
};

enum class ViewportCaptureAdmissionStatus : std::uint8_t
{
	Accepted,
	Full,
	Closed,
};

struct SPARKLE_RENDERER_API ViewportCaptureAdmission
{
	ViewportCaptureAdmissionStatus Status = ViewportCaptureAdmissionStatus::Closed;
	ViewportCaptureId Id;
};

struct SPARKLE_RENDERER_API ViewportCaptureReadback
{
	ViewportCaptureResult Result;
	std::vector<std::byte> Pixels;
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	std::uint32_t RowPitch = 0;
	PixelFormat Format = PixelFormat::Unknown;
};

struct SPARKLE_RENDERER_API ViewportRenderRequest
{
	std::uint64_t ViewportId = 0;
	std::uint64_t Generation = 0;
	RenderViewKind ViewKind = RenderViewKind::Game;
	RenderViewMode ViewMode = RenderViewMode::Lit;
	RenderViewportExtent Extent = {};
	RenderViewSelectionToken ViewSelection = {};
	RenderOutputFlags RequestedOutputs = RenderOutputFlags::FinalColorLdr;
	ViewportExposureOverrides Exposure;
};
