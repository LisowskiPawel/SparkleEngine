// The GBuffer: the per-pixel surface description every lighting and visualization pass reads, for this frame and the one before.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/Resources/PooledResource.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

// The targets that describe a shaded surface, kept so the next frame can evaluate its samples on the surfaces of this one.
struct GBufferHistory final
{
	PooledResourceRef BaseColor;
	PooledResourceRef WorldPixelNormal;
	PooledResourceRef WorldVertexNormal;
	PooledResourceRef Material;
	PooledResourceRef Subsurface;
	PooledResourceRef SceneDepth;
};

struct PreviousGBufferTextures final
{
	FrameGraphTextureHandle BaseColor = {};
	FrameGraphTextureHandle WorldPixelNormal = {};
	FrameGraphTextureHandle WorldVertexNormal = {};
	FrameGraphTextureHandle Material = {};
	FrameGraphTextureHandle Subsurface = {};
	FrameGraphTextureHandle SceneDepth = {};

	// False when no previous frame fits and the textures are stand-ins of undefined contents.
	bool bValid = true;
};

struct GBufferTextures final
{
	// Instance identity: slot + 1; zero denotes background or disabled writes.
	FrameGraphTextureHandle InstanceIdentity = {};
	FrameGraphTextureHandle BaseColor = {};
	FrameGraphTextureHandle WorldPixelNormal = {};
	FrameGraphTextureHandle WorldVertexNormal = {};
	FrameGraphTextureHandle Material = {};
	FrameGraphTextureHandle Emissive = {};
	FrameGraphTextureHandle Subsurface = {};
	FrameGraphTextureHandle MotionVector = {};
	FrameGraphTextureHandle DeviceZ = {};

	// Linear view depth, derived from DeviceZ once the surfaces are written.
	FrameGraphTextureHandle SceneDepth = {};
	PreviousGBufferTextures Previous;
};

GBufferTextures CreateGBufferTextures(FrameGraph& graph, RenderViewportExtent sceneExtent, const GBufferHistory& history);
void QueueGBufferExtraction(FrameGraph& graph, const GBufferTextures& gbuffer, GBufferHistory& history);
