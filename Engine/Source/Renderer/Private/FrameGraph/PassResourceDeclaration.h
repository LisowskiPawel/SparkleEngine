#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/ResourceUsage.h"

#include <string>

struct PassResourceDeclaration
{
	FrameGraphResourceHandle handle = {};
	ResourceUsage usage = ResourceUsage::ShaderRead;
	std::string label;
};
