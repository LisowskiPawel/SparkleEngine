#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

struct UpscalerPassResources final
{
	FrameGraphTextureHandle InputColor = {};
	FrameGraphTextureHandle OutputColor = {};
	FrameGraphTextureHandle Depth = {};
	FrameGraphTextureHandle MotionVectors = {};
	FrameGraphTextureHandle Exposure = {};
};
