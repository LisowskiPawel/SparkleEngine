// The scene and view retained by one frame in flight.

#pragma once

#include "Scene/Frame/RenderSceneFrame.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "View/RenderView.h"

#include <chrono>
#include <cstdint>

struct RenderFrame final
{
	std::uint64_t FrameId = 0u;
	std::chrono::duration<double> UnscaledDelta{};
	RenderSceneFrame Scene = {};
	RenderView View = {};
	RhiOwnedResourceHandle SceneTlas = {};
};
