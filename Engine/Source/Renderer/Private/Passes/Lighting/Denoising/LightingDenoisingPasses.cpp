// Selects and applies the supported denoiser or a filtered copy of the current frame.

#include "Passes/Lighting/Denoising/LightingDenoisingPasses.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Passes/FilteredCopy.h"
#include "Passes/Lighting/Denoising/LightingDenoisingSettings.h"
#include "Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstruction.h"
#include "Passes/RenderFrame.h"

// The debug views show what the passes before the denoiser produced.
static bool IsDenoised(RenderViewMode viewMode) noexcept
{
	return viewMode == RenderViewMode::Lit;
}

const char* GetLightingDenoiserName(LightingDenoiserKind denoiser) noexcept
{
	switch (denoiser)
	{
		case LightingDenoiserKind::FilteredCopy:
			return "Filtered copy";
		case LightingDenoiserKind::NvidiaDlssRayReconstruction:
			return "NVIDIA DLSS Ray Reconstruction";
	}
	return "Unknown";
}

static bool IsLightingDenoiserSupported(LightingDenoiserKind denoiser) noexcept
{
	switch (denoiser)
	{
		case LightingDenoiserKind::FilteredCopy:
			return true;
		case LightingDenoiserKind::NvidiaDlssRayReconstruction:
			return IsDlssRayReconstructionSupported();
	}
	return false;
}

LightingDenoiserKind SelectLightingDenoiser() noexcept
{
	const LightingDenoiserKind requested = CVarLightingDenoiser.Get();
	return IsLightingDenoiserSupported(requested) ? requested : LightingDenoiserKind::FilteredCopy;
}

bool LightingDenoiserIntegratesJitter(const RenderView& view) noexcept
{
	return IsDenoised(view.viewMode) && view.lightingDenoiser == LightingDenoiserKind::NvidiaDlssRayReconstruction;
}

LitSceneColor AddLightingDenoisingPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const LitSceneColor& noisyColor,
	FrameGraphTextureHandle opaqueSceneColor,
	const GBufferTextures& gbuffer,
	const IndirectLightingTextures& indirect)
{
	if (!IsDenoised(frame.View.viewMode))
	{
		return noisyColor;
	}

	switch (frame.View.lightingDenoiser)
	{
		case LightingDenoiserKind::FilteredCopy:
		{
			const FrameGraphTextureDesc destination{.name = "FilteredSceneColor", .extent = noisyColor.Extent, .format = PixelFormat::R32G32B32A32_Float};
			const FrameGraphTextureHandle color = AddFilteredCopyPass(graph, noisyColor.Texture, destination);
			return {.Texture = color, .Extent = noisyColor.Extent, .JitterNdc = noisyColor.JitterNdc};
		}
		case LightingDenoiserKind::NvidiaDlssRayReconstruction:
			return AddDlssRayReconstructionPasses(graph, frame, noisyColor, opaqueSceneColor, gbuffer, indirect);
	}
	throw Diagnostics::Error("The denoising stage was asked for an unknown denoiser.");
}

void ReleaseLightingDenoiser(LightingDenoiserKind denoiser) noexcept
{
	switch (denoiser)
	{
		case LightingDenoiserKind::FilteredCopy:
			return;
		case LightingDenoiserKind::NvidiaDlssRayReconstruction:
			ReleaseDlssRayReconstruction();
			return;
	}
}
