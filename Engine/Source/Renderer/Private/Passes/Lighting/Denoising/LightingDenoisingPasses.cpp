// Resolves lighting with the selected denoiser or passes the current frame through.

#include "Passes/Lighting/Denoising/LightingDenoisingPasses.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Passes/Lighting/Denoising/LightingDenoisingSettings.h"
#include "Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstruction.h"
#include "Passes/RenderFrame.h"

bool LightingDenoiserIntegratesJitter(RenderViewMode viewMode) noexcept
{
	const bool bLightingDenoiserIntegratesJitter = GetLightingDenoiser(viewMode) == LightingDenoiserKind::NvidiaDlssRayReconstruction;
	return bLightingDenoiserIntegratesJitter;
}

LitSceneColor AddLightingDenoisingPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const LitSceneColor& noisyColor,
	FrameGraphTextureHandle opaqueSceneColor,
	const GBufferTextures& gbuffer,
	const IndirectLightingTextures& indirect)
{
	switch (GetLightingDenoiser(frame.View.ViewMode))
	{
		case LightingDenoiserKind::Linear:
			return noisyColor;
		case LightingDenoiserKind::NvidiaDlssRayReconstruction:
		{
			auto addLightingDenoisingPasses = AddDlssRayReconstructionPasses(graph, frame, noisyColor, opaqueSceneColor, gbuffer, indirect);
			return addLightingDenoisingPasses;
		}
	}

	throw Diagnostics::Error("The denoising stage was asked for an unknown denoiser.");
}

void ReleaseLightingDenoiser(LightingDenoiserKind denoiser) noexcept
{
	const bool bIsNvidiaDlssRayReconstruction = denoiser == LightingDenoiserKind::NvidiaDlssRayReconstruction;
	if (bIsNvidiaDlssRayReconstruction)
	{
		ReleaseDlssRayReconstruction();
	}
}
