// Resolves lighting with the selected denoiser or passes the current frame through.

#pragma once

#include "Passes/Lighting/LitSceneColor.h"
#include "Renderer/Public/Passes/Lighting/Denoising/LightingDenoiserKind.h"
#include "Shaders/Resources/RenderViewModeConstants.hlsli"

class FrameGraph;
struct GBufferTextures;
struct IndirectLightingTextures;
struct RenderFrame;

bool LightingDenoiserIntegratesJitter(RenderViewMode viewMode) noexcept;
LitSceneColor AddLightingDenoisingPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const LitSceneColor& noisyColor,
	FrameGraphTextureHandle opaqueSceneColor,
	const GBufferTextures& gbuffer,
	const IndirectLightingTextures& indirect);

// Frees what the denoiser keeps outside the view's history. The GPU must be done with it.
void ReleaseLightingDenoiser(LightingDenoiserKind denoiser) noexcept;
