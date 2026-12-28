// The contract between a frontend and the renderer for one viewport: what to render into it and how its requests are told apart.

#pragma once

#include "Renderer/Public/Viewport/ViewportExposure.h"
#include "Shaders/Resources/RenderViewModeConstants.hlsli"

#include <cstdint>

struct RenderViewportExtent final
{
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;

	bool IsValid() const noexcept
	{
		const bool bValid = Width > 0 && Height > 0;
		return bValid;
	}

	bool operator==(const RenderViewportExtent&) const noexcept = default;
};

struct ViewportRenderRequest final
{
	std::uint64_t ViewportId = 0;
	std::uint64_t Generation = 0;
	RenderViewMode ViewMode = RenderViewMode::Lit;
	RenderViewportExtent Extent = {};
	ViewportExposureOverrides Exposure;
};
