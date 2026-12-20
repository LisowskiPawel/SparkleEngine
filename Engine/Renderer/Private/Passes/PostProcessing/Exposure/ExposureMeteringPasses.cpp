#include "../../../PCH.h"
#include "Passes/PostProcessing/Exposure/ExposureMeteringPasses.h"

#include "Core/Public/Math/MathUtils.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/FrameGraphBufferDesc.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/PostProcessing/Exposure/ExposureDownsampleSceneShader.h"
#include "Passes/PostProcessing/Exposure/ExposureDownsampleTextureShader.h"
#include "Passes/PostProcessing/Exposure/ExposureHistogramShaders.h"

#include <algorithm>
#include <string>

static FrameGraphTextureHandle CreateExposureMomentTexture(FrameGraphBuilder& builder, std::string name, RenderViewportExtent extent)
{
	const auto desc = FrameGraphTextureDesc::CreateColor(name, extent.Width, extent.Height, PixelFormat::R32G32B32A32_Float);
	return builder.CreateTexture(desc);
}

FrameGraphTextureHandle AddExposureHistogramPasses(FrameGraphBuilder& builder, FrameGraphTextureHandle sceneColor, RenderViewportExtent extent)
{
	// Matches the fixed bin layout in ExposureHistogram.hlsli.
	constexpr std::uint32_t histogramBinCount = 512u;
	const auto desc = FrameGraphBufferDesc::Create("ExposureHistogram", histogramBinCount * sizeof(std::uint32_t), sizeof(std::uint32_t));
	const auto histogram = builder.CreateBuffer(desc);
	const auto moments = CreateExposureMomentTexture(builder, "ExposureHistogramMoments0", {1u, 1u});
	constexpr auto queue = EFrameGraphQueuePreference::AsyncCompute;

	auto& clear = builder.AllocParameters<ExposureHistogramClearCS>();
	clear->HistogramCounts = builder.CreateUAV(histogram);
	builder.Dispatch<ExposureHistogramClearCS>(clear, {1u, 1u, 1u}, queue);

	auto& build = builder.AllocParameters<ExposureHistogramBuildCS>();
	build->SceneColor = builder.CreateSRV(sceneColor);
	build->HistogramCounts = builder.CreateUAV(histogram);
	const auto groupsX = MathUtils::DivideRoundUp(extent.Width, 16u);
	const auto groupsY = MathUtils::DivideRoundUp(extent.Height, 16u);
	builder.Dispatch<ExposureHistogramBuildCS>(build, {groupsX, groupsY, 1u}, queue);

	auto& resolve = builder.AllocParameters<ExposureHistogramResolveCS>();
	resolve->HistogramCounts = builder.CreateSRV(histogram);
	resolve->LuminanceMomentsOutput = builder.CreateUAV(moments);
	builder.Dispatch<ExposureHistogramResolveCS>(resolve, {1u, 1u, 1u}, queue);
	return moments;
}

static RenderViewportExtent NextMomentExtent(RenderViewportExtent extent)
{
	const auto width = (std::max) (MathUtils::DivideRoundUp(extent.Width, 2u), 1u);
	const auto height = (std::max) (MathUtils::DivideRoundUp(extent.Height, 2u), 1u);
	return {.Width = width, .Height = height};
}

static ComputeDispatchDesc GetDownsampleGroups(RenderViewportExtent extent)
{
	return {MathUtils::DivideRoundUp(extent.Width, 8u), MathUtils::DivideRoundUp(extent.Height, 8u), 1u};
}

FrameGraphTextureHandle AddExposureDownsamplePasses(FrameGraphBuilder& builder, FrameGraphTextureHandle sceneColor, RenderViewportExtent extent)
{
	constexpr auto queue = EFrameGraphQueuePreference::AsyncCompute;
	auto momentExtent = NextMomentExtent(extent);
	auto moments = CreateExposureMomentTexture(builder, "ExposureDownsampleMoments0", momentExtent);

	auto& seed = builder.AllocParameters<ExposureDownsampleSceneCS>();
	seed->SceneColor = builder.CreateSRV(sceneColor);
	seed->LuminanceMomentsOutput = builder.CreateUAV(moments);
	builder.Dispatch<ExposureDownsampleSceneCS>(seed, GetDownsampleGroups(momentExtent), queue);

	for (std::uint32_t level = 1u; momentExtent.Width > 1u || momentExtent.Height > 1u; ++level)
	{
		momentExtent = NextMomentExtent(momentExtent);
		const auto next = CreateExposureMomentTexture(builder, "ExposureDownsampleMoments" + std::to_string(level), momentExtent);
		auto& reduce = builder.AllocParameters<ExposureDownsampleTextureCS>();
		reduce->LuminanceMomentsInput = builder.CreateSRV(moments);
		reduce->LuminanceMomentsOutput = builder.CreateUAV(next);
		builder.Dispatch<ExposureDownsampleTextureCS>(reduce, GetDownsampleGroups(momentExtent), queue);
		moments = next;
	}
	return moments;
}
