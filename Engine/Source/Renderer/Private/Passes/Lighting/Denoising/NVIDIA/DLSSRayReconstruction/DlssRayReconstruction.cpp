// Denoises, anti-aliases and upscales path-traced lighting with NVIDIA DLSS Ray Reconstruction.

#include "PCH.h"
#include "Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstruction.h"

#include "FrameGraph/FrameGraph.h"
#include "Integrations/NVIDIA/Streamline/StreamlineDlssOptions.h"
#include "Integrations/NVIDIA/Streamline/StreamlineFeaturePass.h"
#include "Integrations/NVIDIA/Streamline/StreamlineFeatureSupport.h"
#include "Integrations/NVIDIA/Streamline/StreamlineViewConstants.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstructionGuides.h"
#include "Passes/RenderFrame.h"

#include <sl.h>
#include <sl_dlss_d.h>

#include <utility>

bool IsDlssRayReconstructionSupported() noexcept
{
	return IsStreamlineFeatureSupported(sl::kFeatureDLSS_RR);
}

static void SetRayReconstructionOptions(const RenderView& view, const sl::DLSSOptions& dlssOptions)
{
	sl::DLSSDOptions options{};
	options.mode = dlssOptions.mode;
	options.outputWidth = dlssOptions.outputWidth;
	options.outputHeight = dlssOptions.outputHeight;
	options.colorBuffersHDR = sl::Boolean::eTrue;
	options.normalRoughnessMode = sl::DLSSDNormalRoughnessMode::ePacked;
	options.worldToCameraView = ToStreamlineMatrix(view.cameraUniform.ViewMTX);
	options.cameraViewToWorld = ToStreamlineMatrix(view.cameraUniform.InvViewMTX);
	// The latest transformer model of this SDK (sl_dlss_d.h). The default is the one before it.
	constexpr sl::DLSSDPreset latestModel = sl::DLSSDPreset::ePresetE;
	options.dlaaPreset = latestModel;
	options.qualityPreset = latestModel;
	options.balancedPreset = latestModel;
	options.performancePreset = latestModel;
	options.ultraPerformancePreset = latestModel;
	const sl::Result result = slDLSSDSetOptions(kStreamlineViewport, options);
	RequireStreamlineSuccess(result, "the DLSS Ray Reconstruction options");
}

// Ray Reconstruction takes the place of DLSS Super Resolution in a frame, so it delivers the output resolution when DLSS is
// the upscaler. Another upscaler still has its own work to do and gets the image at the resolution it was rendered in.
LitSceneColor AddDlssRayReconstructionPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const LitSceneColor& noisyColor,
	FrameGraphTextureHandle opaqueSceneColor,
	const GBufferTextures& gbuffer,
	const IndirectLightingTextures& indirect)
{
	const RenderViewportExtent renderExtent = frame.View.renderExtent;
	const bool bReplacesUpscaler = frame.View.upscaler == UpscalerKind::NvidiaDlss;
	const RenderViewportExtent denoisedExtent = bReplacesUpscaler ? frame.View.outputExtent : renderExtent;
	const UpscalerQualityMode qualityMode = bReplacesUpscaler ? frame.View.upscalerQualityMode : UpscalerQualityMode::NativeAA;

	const DlssRayReconstructionGuides guides = AddDlssRayReconstructionGuidesPass(graph, frame, gbuffer, indirect);
	const FrameGraphTextureHandle denoisedColor = graph.CreateTexture({.name = "DlssReconstructedSceneColor", .extent = denoisedExtent, .format = PixelFormat::R16G16B16A16_Float});

	const sl::DLSSOptions dlssOptions = BuildStreamlineDlssOptions(qualityMode, denoisedExtent);
	SetStreamlineDlssOptions(dlssOptions);
	SetRayReconstructionOptions(frame.View, dlssOptions);

	StreamlineFeaturePassDesc pass{
		.Name = "NvidiaDlssRayReconstruction",
		.Feature = sl::kFeatureDLSS_RR,
		.JitterNdc = noisyColor.JitterNdc.value_or(DirectX::XMFLOAT2{}),
		.Textures = {
			{noisyColor.Texture, sl::kBufferTypeScalingInputColor, renderExtent},
			{denoisedColor, sl::kBufferTypeScalingOutputColor, denoisedExtent},
			{gbuffer.DeviceZ, sl::kBufferTypeDepth, renderExtent},
			{gbuffer.MotionVector, sl::kBufferTypeMotionVectors, renderExtent},
			{gbuffer.WorldNormal, sl::kBufferTypeNormalRoughness, renderExtent},
			{guides.DiffuseAlbedo, sl::kBufferTypeAlbedo, renderExtent},
			{guides.SpecularAlbedo, sl::kBufferTypeSpecularAlbedo, renderExtent},
			{guides.SpecularHitDistance, sl::kBufferTypeSpecularHitDistance, renderExtent}}};
	// Tells the denoiser which part of a pixel a transparent surface added; without it thin glass fades away.
	if (opaqueSceneColor.IsValid())
	{
		pass.Textures.push_back({opaqueSceneColor, sl::kBufferTypeColorBeforeTransparency, renderExtent});
	}
	AddStreamlineFeaturePass(graph, frame, std::move(pass));
	return {.Texture = denoisedColor, .Extent = denoisedExtent};
}

void ReleaseDlssRayReconstruction() noexcept
{
	ReleaseStreamlineFeature(sl::kFeatureDLSS_RR);
}
