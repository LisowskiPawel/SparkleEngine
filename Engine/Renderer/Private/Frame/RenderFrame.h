#pragma once

#include "Scene/Preparation/PreparedRenderScene.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "View/RenderView.h"

#include <chrono>
#include <cstdint>

struct RenderFrame final
{
	std::uint64_t FrameId = 0u;
	std::chrono::duration<double> UnscaledDelta{};
	std::uint32_t FrameInFlightIndex = 0u;
	PreparedRenderScene PreparedScene = {};
	RenderView View = {};
	RhiOwnedResourceHandle SceneTlas = {};
};
