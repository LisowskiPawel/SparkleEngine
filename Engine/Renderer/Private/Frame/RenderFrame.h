#pragma once

#include "Frame/RenderFrameIdentity.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "Scene/RayTracing/RenderRayTracingFrameBindings.h"
#include "View/RenderView.h"

#include <chrono>
#include <cstdint>

struct RenderFrame final
{
	RenderFrameIdentity Identity = {};
	std::chrono::duration<double> UnscaledDelta{};
	std::uint32_t FrameInFlightIndex = 0u;
	PreparedRenderScene PreparedScene = {};
	RenderView View = {};
	RenderRayTracingFrameBindings RayTracingBindings = {};
};
