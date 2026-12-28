// Current exposure and the previous exposure, when available.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/Resources/PooledResource.h"

class FrameGraph;

struct ExposureTextures final
{
	FrameGraphTextureHandle Current = {};
	FrameGraphTextureHandle Previous = {};

	// False when no previous frame adapted and Previous is a stand-in of undefined contents.
	bool bPreviousValid = false;
};

ExposureTextures CreateExposureTextures(FrameGraph& graph, const PooledResourceRef& history);
