#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
class RendererImageProviderStack;
struct UpscalerPassResources;

void AddNvidiaDlssUpscalePass(FrameGraph& graph, RenderViewportExtent renderExtent, RenderViewportExtent outputExtent, RendererImageProviderStack& imageProviders, const UpscalerPassResources& inputs);
