// Upscales and anti-aliases the lit scene with NVIDIA DLSS Super Resolution.

#include "PCH.h"
#include "Passes/PostProcessing/Upscaling/NVIDIA/DLSS/DlssUpscaling.h"

#include "FrameGraph/FrameGraph.h"
#include "Integrations/NVIDIA/Streamline/StreamlineFeaturePass.h"
#include "Integrations/NVIDIA/Streamline/StreamlineFeatureSupport.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/LitSceneColor.h"
#include "Passes/PostProcessing/Upscaling/NVIDIA/DLSS/DlssSettings.h"
#include "Passes/RenderFrame.h"

#include <sl.h>
#include <sl_dlss.h>

bool IsDlssSupported() noexcept
{
	const bool bDlssSupported = IsStreamlineFeatureSupported(sl::kFeatureDLSS);
	return bDlssSupported;
}

RenderViewportExtent ResolveDlssRenderExtent(RenderViewportExtent outputExtent)
{
	// NVIDIA Streamline ProgrammingGuideDLSS.md, section 3.0. The driver selects the input size for this preset.
	const sl::DLSSOptions options = GetDlssOptions(outputExtent);
	sl::DLSSOptimalSettings settings{};
	const sl::Result result = slDLSSGetOptimalSettings(options, settings);
	RequireStreamlineSuccess(result, "the DLSS output extent");

	auto dlssRenderExtent = RenderViewportExtent{settings.optimalRenderWidth, settings.optimalRenderHeight};
	return dlssRenderExtent;
}

FrameGraphTextureHandle AddDlssUpscalingPass(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& sceneColor, const GBufferTextures& gbuffer, FrameGraphTextureHandle exposure)
{
	const RenderViewportExtent renderExtent = frame.View.RenderExtent;
	const RenderViewportExtent outputExtent = frame.View.OutputExtent;
	const FrameGraphTextureHandle upscaledColor = graph.CreateTexture({.Name = "DlssUpscaledSceneColor", .Extent = outputExtent, .Format = PixelFormat::R16G16B16A16_Float});

	const sl::DLSSOptions options = GetDlssOptions(outputExtent);
	SetStreamlineDlssOptions(options);

	StreamlineFeaturePassDesc pass{
		.Name = "NvidiaDlssUpscaling",
		.Feature = sl::kFeatureDLSS,
		.NdcJitter = sceneColor.NdcJitter.value_or(DirectX::XMFLOAT2{}),
		.Textures = {
			{sceneColor.Texture, sl::kBufferTypeScalingInputColor, renderExtent},
			{upscaledColor, sl::kBufferTypeScalingOutputColor, outputExtent},
			{gbuffer.DeviceZ, sl::kBufferTypeDepth, renderExtent},
			{gbuffer.MotionVector, sl::kBufferTypeMotionVectors, renderExtent},
			{exposure, sl::kBufferTypeExposure, {1u, 1u}}}};
	AddStreamlineFeaturePass(graph, frame, std::move(pass));
	return upscaledColor;
}

void ReleaseDlss() noexcept
{
	ReleaseStreamlineFeature(sl::kFeatureDLSS);
}
