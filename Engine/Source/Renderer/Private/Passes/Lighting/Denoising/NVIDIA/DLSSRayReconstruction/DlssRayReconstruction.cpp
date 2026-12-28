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
	const bool bDlssRayReconstructionSupported = IsStreamlineFeatureSupported(sl::kFeatureDLSS_RR);
	return bDlssRayReconstructionSupported;
}

LitSceneColor AddDlssRayReconstructionPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const LitSceneColor& noisyColor,
	FrameGraphTextureHandle opaqueSceneColor,
	const GBufferTextures& gbuffer,
	const IndirectLightingTextures& indirect)
{
	const RenderViewportExtent renderExtent = frame.View.RenderExtent;
	const RenderViewportExtent denoisedExtent = ConfigureDlssRayReconstruction(frame.View);

	const DlssRayReconstructionGuides guides = AddDlssRayReconstructionGuidesPass(graph, frame.View, gbuffer, indirect);
	const FrameGraphTextureHandle denoisedColor = graph.CreateTexture({.Name = "DlssReconstructedSceneColor", .Extent = denoisedExtent, .Format = PixelFormat::R16G16B16A16_Float});

	StreamlineFeaturePassDesc pass{
		.Name = "NvidiaDlssRayReconstruction",
		.Feature = sl::kFeatureDLSS_RR,
		.JitterNdc = noisyColor.JitterNdc.value_or(DirectX::XMFLOAT2{}),
		.Textures = {
			{noisyColor.Texture, sl::kBufferTypeScalingInputColor, renderExtent},
			{denoisedColor, sl::kBufferTypeScalingOutputColor, denoisedExtent},
			{gbuffer.DeviceZ, sl::kBufferTypeDepth, renderExtent},
			{gbuffer.MotionVector, sl::kBufferTypeMotionVectors, renderExtent},
			{gbuffer.WorldPixelNormal, sl::kBufferTypeNormalRoughness, renderExtent},
			{guides.DiffuseAlbedo, sl::kBufferTypeAlbedo, renderExtent},
			{guides.SpecularAlbedo, sl::kBufferTypeSpecularAlbedo, renderExtent},
			{guides.SpecularHitDistance, sl::kBufferTypeSpecularHitDistance, renderExtent}}};

	// Tells the denoiser which part of a pixel a transparent surface added; without it thin glass fades away.
	const bool bOpaqueSceneColorValid = opaqueSceneColor.IsValid();
	if (bOpaqueSceneColorValid)
	{
		pass.Textures.push_back({opaqueSceneColor, sl::kBufferTypeColorBeforeTransparency, renderExtent});
	}

	AddStreamlineFeaturePass(graph, frame, std::move(pass));
	LitSceneColor addDlssRayReconstructionPasses = {.Texture = denoisedColor, .Extent = denoisedExtent};
	return addDlssRayReconstructionPasses;
}

void ReleaseDlssRayReconstruction() noexcept
{
	ReleaseStreamlineFeature(sl::kFeatureDLSS_RR);
}
