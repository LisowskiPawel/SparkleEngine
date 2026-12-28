// The lighting denoising stage: picks a denoiser the device supports and removes the path tracer's noise with it.

#pragma once

#include "Passes/Lighting/LitSceneColor.h"
#include "Renderer/Public/Settings/EngineRenderingDenoisingTypes.h"

class FrameGraph;
struct GBufferTextures;
struct IndirectLightingTextures;
struct RenderFrame;
struct RenderViewCameraData;

const char* GetLightingDenoiserName(LightingDenoiserKind denoiser) noexcept;
// The denoiser the settings ask for, or Linear when the device cannot run it.
LightingDenoiserKind SelectLightingDenoiser() noexcept;
// Drops what the frame's denoiser kept from frames this one does not continue.
void DiscardStaleLightingDenoisingHistory(const RenderFrame& frame, const RenderViewCameraData& camera) noexcept;
// Whether the denoiser turns the sub-pixel offsets of successive frames into detail. Without that they only shake the image.
bool LightingDenoiserIntegratesJitter(const RenderFrame& frame) noexcept;
LitSceneColor AddLightingDenoisingPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const LitSceneColor& noisyColor,
	FrameGraphTextureHandle opaqueSceneColor,
	const GBufferTextures& gbuffer,
	const IndirectLightingTextures& indirect);
// Frees what the denoiser keeps outside the view's history. The GPU must be done with it.
void ReleaseLightingDenoiser(LightingDenoiserKind denoiser) noexcept;
