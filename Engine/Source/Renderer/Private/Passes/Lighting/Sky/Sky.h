#pragma once

#include "Core/Public/Console/CVar.h"

extern ConsoleVariable<bool> CVarSkyEnabled;

struct RenderFrame;

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct RenderFrameGraphResources;

void AddSkyPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources);
