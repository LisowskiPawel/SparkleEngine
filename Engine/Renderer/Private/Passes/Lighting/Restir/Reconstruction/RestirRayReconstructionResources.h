#pragma once

#include "RayReconstruction/RayReconstructionPass.h"

class FrameGraph;
struct RenderFrameGraphResources;

void CreateRayReconstructionGuideRenderTargets(FrameGraph& graph, RenderViewportExtent renderExtent, RenderFrameGraphResources& resources);

RayReconstructionPassResources CreateRestirRayReconstructionResources(FrameGraph& graph, RenderViewportExtent renderExtent, const RenderFrameGraphResources& resources);
