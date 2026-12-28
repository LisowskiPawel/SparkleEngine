// The lighting denoising stage: picks a denoiser the device supports and removes the path tracer's noise with it.

#include "Passes/Lighting/Denoising/LightingDenoisingPasses.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Passes/FrameHistory.h"
#include "Passes/Lighting/Denoising/LightingDenoisingSettings.h"
#include "Passes/Lighting/Denoising/Linear/LinearDenoising.h"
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
		case LightingDenoiserKind::Linear:
			return "Linear";
		case LightingDenoiserKind::NvidiaDlssRayReconstruction:
			return "NVIDIA DLSS Ray Reconstruction";
	}
	return "Unknown";
}

static bool IsLightingDenoiserSupported(LightingDenoiserKind denoiser) noexcept
{
	switch (denoiser)
	{
		case LightingDenoiserKind::Linear:
			return true;
		case LightingDenoiserKind::NvidiaDlssRayReconstruction:
			return IsDlssRayReconstructionSupported();
	}
	return false;
}

LightingDenoiserKind SelectLightingDenoiser() noexcept
{
	const LightingDenoiserKind requested = CVarLightingDenoiser.Get();
	return IsLightingDenoiserSupported(requested) ? requested : LightingDenoiserKind::Linear;
}

void DiscardStaleLightingDenoisingHistory(const RenderFrame& frame, const RenderViewCameraData& camera) noexcept
{
	if (frame.View.lightingDenoiser == LightingDenoiserKind::Linear)
	{
		DiscardLinearDenoisingHistoryOfChangedImage(frame.History->LinearDenoising, camera, frame.Scene, frame.History->RestirLighting.SampleDomain);
	}
}

bool LightingDenoiserIntegratesJitter(const RenderFrame& frame) noexcept
{
	if (!IsDenoised(frame.View.viewMode))
	{
		return false;
	}
	// A mean of one frame has nothing to integrate the offset with.
	return frame.View.lightingDenoiser != LightingDenoiserKind::Linear || frame.History->LinearDenoising.FrameCount > 0u;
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
		case LightingDenoiserKind::Linear:
			return AddLinearDenoisingPass(graph, frame, noisyColor);
		case LightingDenoiserKind::NvidiaDlssRayReconstruction:
			return AddDlssRayReconstructionPasses(graph, frame, noisyColor, opaqueSceneColor, gbuffer, indirect);
	}
	throw Diagnostics::Error("The denoising stage was asked for an unknown denoiser.");
}

void ReleaseLightingDenoiser(LightingDenoiserKind denoiser) noexcept
{
	switch (denoiser)
	{
		case LightingDenoiserKind::Linear:
			return;
		case LightingDenoiserKind::NvidiaDlssRayReconstruction:
			ReleaseDlssRayReconstruction();
			return;
	}
}
