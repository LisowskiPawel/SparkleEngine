#pragma once

struct RenderFrame;

#include "FrameGraph/FrameGraphTextureHandle.h"

class FrameGraphBuilder;
struct RenderFrameGraphResources;

void AddExposureAdaptationPass(FrameGraphBuilder& builder, const RenderFrame& frame, FrameGraphTextureHandle luminanceMoments, const RenderFrameGraphResources& resources);
