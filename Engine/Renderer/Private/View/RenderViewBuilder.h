#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <cstdint>

class RenderViewState;
struct RenderView;
struct RenderViewCameraData;

struct RenderViewBuildRequest final
{
	const RenderViewCameraData& Camera;
	const ViewportRenderRequest& ViewportRequest;
	RenderViewportExtent RenderExtent = {};
	RenderViewportExtent OutputExtent = {};
	std::uint64_t FrameId = 0u;
	std::uint64_t SceneGeneration = 0u;
	std::uint64_t ShaderGeneration = 0u;
	std::uint64_t ImageProviderGeneration = 0u;
	std::uint64_t GraphTopologyGeneration = 0u;
};

void BuildRenderView(RenderView& output, RenderViewState& state, const RenderViewBuildRequest& request) noexcept;
