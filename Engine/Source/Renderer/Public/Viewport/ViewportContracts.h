// The contract between a frontend and the renderer for one viewport: what to render into it and how its requests are told apart.

#pragma once

#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"
#include "Shaders/Resources/RenderViewModeConstants.hlsli"

#include <cstdint>

struct RenderViewportExtent final
{
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;

	bool IsValid() const noexcept { return Width > 0 && Height > 0; }

	bool operator==(const RenderViewportExtent&) const noexcept = default;
};

struct ViewportExposureOverrides final
{
	EngineExposureSettings Values;
	bool bOverrideMode = false;
	bool bOverrideManualEv100 = false;
	bool bOverrideCompensation = false;
	bool bOverrideTargetLuminance = false;
	bool bOverrideMinimumEv100 = false;
	bool bOverrideMaximumEv100 = false;
	bool bOverrideAdaptationSpeedUp = false;
	bool bOverrideAdaptationSpeedDown = false;

	bool operator==(const ViewportExposureOverrides&) const noexcept = default;
};

struct ViewportRenderRequest final
{
	std::uint64_t ViewportId = 0;
	std::uint64_t Generation = 0;
	RenderViewMode ViewMode = RenderViewMode::Lit;
	RenderViewportExtent Extent = {};
	ViewportExposureOverrides Exposure;
};
