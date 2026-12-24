#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "ResourceUsage.h"

#include <string>

struct PassResourceDeclaration
{
	FrameGraphResourceHandle handle = {};
	ResourceUsage usage = ResourceUsage::ShaderRead;
	std::string label;
};
