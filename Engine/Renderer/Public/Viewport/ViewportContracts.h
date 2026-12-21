#pragma once

#include "../RendererAPI.h"
#include "../Settings/EngineRenderingDisplayTypes.h"
#include "Assets/Shaders/Resources/RenderViewModeConstants.hlsli"

#include <cstdint>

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
	EngineExposureSettings Values;
	bool bOverrideMode = false;
	bool bOverrideMeteringMethod = false;
	bool bOverrideManualExposure = false;
	bool bOverrideCompensation = false;
	bool bOverrideTargetLuminance = false;
	bool bOverrideMinimum = false;
	bool bOverrideMaximum = false;
	bool bOverrideAdaptationSpeedUp = false;
	bool bOverrideAdaptationSpeedDown = false;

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
