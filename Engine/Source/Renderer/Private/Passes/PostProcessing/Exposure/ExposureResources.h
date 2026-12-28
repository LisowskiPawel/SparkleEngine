// The exposure a frame is displayed with, and the adapted exposure the next frame continues from.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/Resources/PooledResource.h"

class FrameGraph;

struct ExposureTextures final
{
	FrameGraphTextureHandle Exposure = {};
	FrameGraphTextureHandle Adapted = {};
	FrameGraphTextureHandle Previous = {};
	// False when no previous frame adapted and Previous is a stand-in of undefined contents.
	bool bPreviousValid = false;
};

ExposureTextures CreateExposureTextures(FrameGraph& graph, const PooledResourceRef& history);
