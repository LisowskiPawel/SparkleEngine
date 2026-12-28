// Selects and applies the supported denoiser or a filtered copy of the current frame.

#pragma once

#include "Passes/Lighting/LitSceneColor.h"
#include "Renderer/Public/Settings/EngineRenderingDenoisingTypes.h"

class FrameGraph;
struct GBufferTextures;
struct IndirectLightingTextures;
struct RenderFrame;
struct RenderView;

const char* GetLightingDenoiserName(LightingDenoiserKind denoiser) noexcept;
LightingDenoiserKind SelectLightingDenoiser() noexcept;
bool LightingDenoiserIntegratesJitter(const RenderView& view) noexcept;
LitSceneColor AddLightingDenoisingPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const LitSceneColor& noisyColor,
	FrameGraphTextureHandle opaqueSceneColor,
	const GBufferTextures& gbuffer,
	const IndirectLightingTextures& indirect);
// Frees what the denoiser keeps outside the view's history. The GPU must be done with it.
void ReleaseLightingDenoiser(LightingDenoiserKind denoiser) noexcept;
