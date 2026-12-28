// The output resolution, quality and model for DLSS Ray Reconstruction.

#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

struct RenderView;

RenderViewportExtent ConfigureDlssRayReconstruction(const RenderView& view);
