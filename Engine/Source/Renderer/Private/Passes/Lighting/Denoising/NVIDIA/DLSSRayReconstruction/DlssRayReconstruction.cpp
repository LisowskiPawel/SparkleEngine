// Denoises, anti-aliases and upscales path-traced lighting with NVIDIA DLSS Ray Reconstruction.

#include "PCH.h"
#include "Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstruction.h"

#include "FrameGraph/FrameGraph.h"
#include "Integrations/NVIDIA/Streamline/StreamlineFeaturePass.h"
#include "Integrations/NVIDIA/Streamline/StreamlineFeatureSupport.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstructionGuides.h"
#include "Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstructionSettings.h"
#include "Passes/RenderFrame.h"

#include <sl.h>
#include <sl_dlss_d.h>

#include <utility>

bool IsDlssRayReconstructionSupported() noexcept
{
	return IsStreamlineFeatureSupported(sl::kFeatureDLSS_RR);
}

FrameGraphTextureHandle AddDlssRayReconstructionPass(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer, const DlssRayReconstructionGuides& guides)
{
	const RenderViewportExtent denoisedExtent = ConfigureDlssRayReconstruction(frame.View);

	const FrameGraphTextureHandle denoisedColor = graph.CreateTexture({.Name = "DlssReconstructedSceneColor", .Extent = denoisedExtent, .Format = PixelFormat::R16G16B16A16_Float});

	StreamlineFeaturePassDesc pass{
		.Name = "NvidiaDlssRayReconstruction",
		.Feature = sl::kFeatureDLSS_RR,
		.Textures = {
			{guides.PreExposedNoisyColor, sl::kBufferTypeScalingInputColor},
			{denoisedColor, sl::kBufferTypeScalingOutputColor},
			{gbuffer.DeviceZ, sl::kBufferTypeDepth},
			{gbuffer.MotionVector, sl::kBufferTypeMotionVectors},
			{gbuffer.WorldPixelNormal, sl::kBufferTypeNormalRoughness},
			{guides.DiffuseAlbedo, sl::kBufferTypeAlbedo},
			{guides.SpecularAlbedo, sl::kBufferTypeSpecularAlbedo},
			{guides.SpecularHitDistance, sl::kBufferTypeSpecularHitDistance}}};

	// Tells the denoiser which part of a pixel a transparent surface added; without it thin glass fades away.
	const bool bHasOpaqueGuide = guides.PreExposedOpaqueColor.IsValid();
	if (bHasOpaqueGuide)
	{
		pass.Textures.push_back({guides.PreExposedOpaqueColor, sl::kBufferTypeColorBeforeTransparency});
	}

	AddStreamlineFeaturePass(graph, frame, std::move(pass));
	return denoisedColor;
}

void ReleaseDlssRayReconstruction() noexcept
{
	ReleaseStreamlineFeature(sl::kFeatureDLSS_RR);
}
