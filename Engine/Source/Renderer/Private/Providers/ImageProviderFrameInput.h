// What an image provider (upscaling or reconstruction) needs to know about the frame it resolves.

#pragma once

#include "ShaderData/ViewCameraUniformData.h"
#include "ShaderData/ViewTemporalUniformData.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <cstdint>

struct ImageProviderFrameInput final
{
	RenderViewportExtent RenderExtent = {};
	RenderViewportExtent OutputExtent = {};
	std::uint64_t FrameId = 0;
	ViewCameraUniformData Camera = {};
	ViewTemporalUniformData Temporal = {};
	bool bResetHistory = true;
};
