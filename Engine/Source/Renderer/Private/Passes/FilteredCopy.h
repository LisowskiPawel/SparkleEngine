// Copies a color texture to a new texture at the requested resolution with bilinear filtering.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/FrameGraphTextureDesc.h"

class FrameGraph;

FrameGraphTextureHandle AddFilteredCopyPass(FrameGraph& graph, FrameGraphTextureHandle source, const FrameGraphTextureDesc& destination);
