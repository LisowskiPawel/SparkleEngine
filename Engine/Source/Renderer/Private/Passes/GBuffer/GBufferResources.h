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

struct GBufferSurfaceTextures
{
	FrameGraphTextureHandle BaseColor = {};
	FrameGraphTextureHandle WorldPixelNormal = {};
	FrameGraphTextureHandle WorldVertexNormal = {};
	FrameGraphTextureHandle Material = {};
	FrameGraphTextureHandle Subsurface = {};
	FrameGraphTextureHandle SceneDepth = {};
};

struct PreviousGBufferTextures final : GBufferSurfaceTextures
{
	// False when no previous frame fits and the textures are stand-ins of undefined contents.
	bool bValid = true;
};

struct GBufferTextures final : GBufferSurfaceTextures
{
	// Instance identity is the scene slot plus one. Zero denotes the background.
	FrameGraphTextureHandle InstanceIdentity = {};
	FrameGraphTextureHandle Emissive = {};
	FrameGraphTextureHandle MotionVector = {};
	FrameGraphTextureHandle DeviceZ = {};
	PreviousGBufferTextures Previous;
};

GBufferTextures CreateGBufferTextures(FrameGraph& graph, RenderViewportExtent sceneExtent, const GBufferHistory& history);
void QueueGBufferExtraction(FrameGraph& graph, const GBufferSurfaceTextures& surface, GBufferHistory& history);
