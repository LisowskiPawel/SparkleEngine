// The contract between a frontend and the renderer for one viewport: what to render into it and how its requests are told apart.

#pragma once

#include "Renderer/Public/RendererAPI.h"
#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"
#include "Shaders/Resources/RenderViewModeConstants.hlsli"

#include <cstdint>

enum class RenderViewKind : std::uint8_t
{
	Game = 0,
	Scene = 1,
};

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

struct SPARKLE_RENDERER_API ViewportRenderRequest
{
	std::uint64_t ViewportId = 0;
	std::uint64_t Generation = 0;
	RenderViewKind ViewKind = RenderViewKind::Game;
	RenderViewMode ViewMode = RenderViewMode::Lit;
	RenderViewportExtent Extent = {};
	RenderViewSelectionToken ViewSelection = {};
	ViewportExposureOverrides Exposure;
};
