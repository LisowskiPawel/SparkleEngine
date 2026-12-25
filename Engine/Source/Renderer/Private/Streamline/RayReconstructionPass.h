// DLSS Ray Reconstruction as a pass of the frame's render graph.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
class StreamlineDlssProvider;

struct RayReconstructionPassResources final
{
	FrameGraphTextureHandle NoisyInputColor = {};
	FrameGraphTextureHandle OutputColor = {};
	FrameGraphTextureHandle Depth = {};
	FrameGraphTextureHandle MotionVectors = {};
	FrameGraphTextureHandle Exposure = {};
	FrameGraphTextureHandle Normals = {};
	FrameGraphTextureHandle Roughness = {};
	FrameGraphTextureHandle DiffuseAlbedo = {};
	FrameGraphTextureHandle SpecularAlbedo = {};
	FrameGraphTextureHandle SpecularHitDistance = {};
};

void AddRayReconstructionPass(
	FrameGraph& graph,
	StreamlineDlssProvider& provider,
	const char* passName,
	RenderViewportExtent renderExtent,
	RenderViewportExtent outputExtent,
	const RayReconstructionPassResources& inputs);
