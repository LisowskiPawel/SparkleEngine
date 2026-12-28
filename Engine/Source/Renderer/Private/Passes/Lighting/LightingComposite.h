// Sums the direct, indirect and emitted light of each surface into the scene color.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "RHI/Public/Formats/PixelFormat.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct DirectLightingTextures;
struct GBufferTextures;
struct IndirectLightingTextures;

inline constexpr PixelFormat kSceneColorFormat = PixelFormat::R32G32B32A32_Float;

// Returns the scene color it creates.
FrameGraphTextureHandle AddLightingCompositePass(
	FrameGraph& graph,
	RenderViewportExtent sceneExtent,
	const GBufferTextures& gbuffer,
	const DirectLightingTextures& direct,
	const IndirectLightingTextures& indirect);
