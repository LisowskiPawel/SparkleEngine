#pragma once

struct RenderFrame;

#include "Passes/RenderFrameGraphSettings.h"

class FrameGraph;
struct RenderFrameGraphResources;

void AddExposurePasses(FrameGraph& graph, const RenderFrame& frame, const RenderFrameGraphSettings& settings, const RenderFrameGraphResources& resources);
