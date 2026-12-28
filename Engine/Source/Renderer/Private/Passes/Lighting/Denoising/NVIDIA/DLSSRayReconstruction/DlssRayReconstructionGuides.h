// Describes each pixel's surface the way DLSS Ray Reconstruction needs it to separate lighting from material detail.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct GBufferTextures;
struct IndirectLightingTextures;
struct RenderView;

struct DlssRayReconstructionGuides final
{
	FrameGraphTextureHandle DiffuseAlbedo;
	FrameGraphTextureHandle SpecularAlbedo;
	FrameGraphTextureHandle SpecularHitDistance;
};

DlssRayReconstructionGuides AddDlssRayReconstructionGuidesPass(FrameGraph& graph, const RenderView& view, const GBufferTextures& gbuffer, const IndirectLightingTextures& indirect);
