// The reservoirs ReSTIR keeps per pixel: a frame's textures, the ones kept for the next frame and the lighting setup they were sampled from.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/Resources/PooledResource.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <cstdint>
#include <string>

class FrameGraph;
struct RenderLightRows;

struct RestirReservoirHistory final
{
	PooledResourceRef Sample;
	PooledResourceRef Weight;
};

struct RestirLightingHistory final
{
	RestirReservoirHistory Direct;
	RestirReservoirHistory Indirect;

	// Identifies the light list, sky and sampling settings the stored reservoirs refer to.
	std::uint64_t SampleDomain = 0;
};

// Reservoirs keep a light index or a path seed and evaluate it again on the current scene, so moving objects, poses
// and light edits keep their history. A changed light list renumbers those indices, and changed sampling settings
// change what a reservoir weight means: both discard the reservoirs.
void DiscardRestirHistoryOfChangedLighting(RestirLightingHistory& history, const RenderLightRows& rows, bool bSkyEnabled) noexcept;

// One reservoir per pixel as a frame's graph sees it.
struct RestirReservoirTextures final
{
	FrameGraphTextureHandle Sample;
	FrameGraphTextureHandle Weight;

	// False when no usable history exists and the textures are stand-ins of undefined contents.
	bool bValid = true;
};

RestirReservoirTextures CreateRestirReservoirTextures(FrameGraph& graph, RenderViewportExtent extent, const std::string& name);
RestirReservoirTextures RegisterRestirReservoirHistory(FrameGraph& graph, const RestirReservoirHistory& history, RenderViewportExtent extent, const std::string& name);
void QueueRestirReservoirExtraction(FrameGraph& graph, const RestirReservoirTextures& reservoir, RestirReservoirHistory& history);
