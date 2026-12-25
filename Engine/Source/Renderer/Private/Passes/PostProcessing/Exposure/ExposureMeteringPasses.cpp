#include "Passes/PostProcessing/Exposure/ExposureMeteringPasses.h"

#include "Core/Public/Math/MathUtils.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/FrameGraphBufferDesc.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/PostProcessing/Exposure/ExposureDownsampleShaders.h"
#include "Passes/PostProcessing/Exposure/ExposureHistogramShaders.h"

#include <algorithm>
#include <string>

static FrameGraphTextureHandle CreateExposureMomentTexture(FrameGraph& graph, std::string name, RenderViewportExtent extent)
{
	const auto desc = FrameGraphTextureDesc::CreateColor(name, extent.Width, extent.Height, PixelFormat::R32G32B32A32_Float);
	return graph.CreateTexture(desc);
}

FrameGraphTextureHandle AddExposureHistogramPasses(FrameGraph& graph, FrameGraphTextureHandle sceneColor, RenderViewportExtent extent)
{
	// Matches the fixed bin layout in ExposureHistogram.hlsli.
	constexpr std::uint32_t histogramBinCount = 512u;
	const auto desc = FrameGraphBufferDesc::Create("ExposureHistogram", histogramBinCount * sizeof(std::uint32_t), sizeof(std::uint32_t));
	const auto histogram = graph.CreateBuffer(desc);
	const auto moments = CreateExposureMomentTexture(graph, "ExposureHistogramMoments0", {1u, 1u});
	constexpr auto queue = ERhiQueueType::Compute;

	auto& clear = graph.AllocParameters<ExposureHistogramClearCS>();
	clear->HistogramCounts = histogram;
	graph.Dispatch<ExposureHistogramClearCS>(clear, {1u, 1u, 1u}, queue);

	auto& build = graph.AllocParameters<ExposureHistogramBuildCS>();
	build->SceneColor = sceneColor;
	build->HistogramCounts = histogram;
	const auto buildGroupCount = ComputeDispatchDesc::Cover2D(extent, 16u, 16u);
	graph.Dispatch<ExposureHistogramBuildCS>(build, buildGroupCount, queue);

	auto& resolve = graph.AllocParameters<ExposureHistogramResolveCS>();
	resolve->HistogramCounts = histogram;
	resolve->LuminanceMomentsOutput = moments;
	graph.Dispatch<ExposureHistogramResolveCS>(resolve, {1u, 1u, 1u}, queue);
	return moments;
}

static RenderViewportExtent NextMomentExtent(RenderViewportExtent extent)
{
	const auto width = (std::max)(MathUtils::DivideRoundUp(extent.Width, 2u), 1u);
	const auto height = (std::max)(MathUtils::DivideRoundUp(extent.Height, 2u), 1u);
	return {.Width = width, .Height = height};
}

FrameGraphTextureHandle AddExposureDownsamplePasses(FrameGraph& graph, FrameGraphTextureHandle sceneColor, RenderViewportExtent extent)
{
	constexpr auto queue = ERhiQueueType::Compute;
	auto momentExtent = NextMomentExtent(extent);
	auto moments = CreateExposureMomentTexture(graph, "ExposureDownsampleMoments0", momentExtent);

	auto& seed = graph.AllocParameters<ExposureDownsampleSceneCS>();
	seed->LuminanceMomentsInput = sceneColor;
	seed->LuminanceMomentsOutput = moments;
	const auto seedGroupCount = ComputeDispatchDesc::Cover2D(momentExtent, 8u, 8u);
	graph.Dispatch<ExposureDownsampleSceneCS>(seed, seedGroupCount, queue);

	for (std::uint32_t level = 1u; momentExtent.Width > 1u || momentExtent.Height > 1u; ++level)
	{
		momentExtent = NextMomentExtent(momentExtent);
		const auto next = CreateExposureMomentTexture(graph, "ExposureDownsampleMoments" + std::to_string(level), momentExtent);
		auto& reduce = graph.AllocParameters<ExposureDownsampleTextureCS>();
		reduce->LuminanceMomentsInput = moments;
		reduce->LuminanceMomentsOutput = next;
		const auto reduceGroupCount = ComputeDispatchDesc::Cover2D(momentExtent, 8u, 8u);
		graph.Dispatch<ExposureDownsampleTextureCS>(reduce, reduceGroupCount, queue);
		moments = next;
	}
	return moments;
}
