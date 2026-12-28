// Everything one frame in flight renders from: its scene snapshot, its view and the history of the view's previous frame.

#pragma once

#include "Scene/Frame/RenderSceneFrame.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "View/RenderView.h"

#include <chrono>
#include <cstdint>

struct FrameHistory;

struct RenderFrame final
{
	std::uint64_t FrameId = 0u;
	std::chrono::duration<double> UnscaledDelta{};
	RenderSceneFrame Scene = {};
	RenderView View = {};
	RhiOwnedResourceHandle SceneTlas = {};

	// The view state owns the history; passes read last frame's entries and queue this frame's to replace them.
	FrameHistory* History = nullptr;
};
