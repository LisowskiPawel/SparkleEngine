// Denoises, anti-aliases and upscales path-traced lighting with NVIDIA DLSS Ray Reconstruction.

#pragma once

#include "Passes/Lighting/LitSceneColor.h"

class FrameGraph;
struct GBufferTextures;
struct IndirectLightingTextures;
struct RenderFrame;

bool IsDlssRayReconstructionSupported() noexcept;
LitSceneColor AddDlssRayReconstructionPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const LitSceneColor& noisyColor,
	FrameGraphTextureHandle opaqueSceneColor,
	const GBufferTextures& gbuffer,
	const IndirectLightingTextures& indirect);
void ReleaseDlssRayReconstruction() noexcept;
