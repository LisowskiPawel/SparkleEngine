#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

struct SceneRenderTargets
{
	FrameGraphTextureHandle SceneColor = {};
	FrameGraphTextureHandle SceneDepth = {};
};

struct GBufferRenderTargets
{
	// Instance identity: slot + 1; zero denotes background or disabled writes.
	FrameGraphTextureHandle InstanceIdentity = {};
	FrameGraphTextureHandle BaseColor = {};
	FrameGraphTextureHandle WorldNormal = {};
	FrameGraphTextureHandle WorldTangent = {};
	FrameGraphTextureHandle Material = {};
	FrameGraphTextureHandle Emissive = {};
	FrameGraphTextureHandle Subsurface = {};
	FrameGraphTextureHandle MotionVector = {};
	FrameGraphTextureHandle DeviceZ = {};
};

struct LightingRenderTargets
{
	FrameGraphTextureHandle DirectDiffuse = {};
	FrameGraphTextureHandle DirectSpecular = {};
	FrameGraphTextureHandle DirectSubsurface = {};
	FrameGraphTextureHandle IndirectDiffuse = {};
	FrameGraphTextureHandle IndirectSpecular = {};

	struct RayReconstructionGuides final
	{
		FrameGraphTextureHandle DiffuseAlbedo = {};
		FrameGraphTextureHandle SpecularAlbedo = {};
		FrameGraphTextureHandle Roughness = {};
		FrameGraphTextureHandle SpecularHitDistance = {};
	} ReconstructionGuides;
};
