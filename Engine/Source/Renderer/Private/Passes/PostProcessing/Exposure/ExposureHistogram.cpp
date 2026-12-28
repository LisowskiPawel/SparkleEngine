// Meters scene luminance through a histogram, so small bright or dark areas do not dominate the exposure.

#include "Passes/PostProcessing/Exposure/ExposureHistogram.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/Lighting/LitSceneColor.h"
#include "RHI/Public/Shaders/GlobalShader.h"

class ExposureHistogramClearCS final : public GlobalShader<ExposureHistogramClearCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_BUFFER_UAV(uint32_t, HistogramCounts)
	END_SHADER_PARAMETER_STRUCT()
};

class ExposureHistogramBuildCS final : public GlobalShader<ExposureHistogramBuildCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneColor)
		SHADER_PARAMETER_BUFFER_UAV(uint32_t, HistogramCounts)
	END_SHADER_PARAMETER_STRUCT()
};

class ExposureHistogramResolveCS final : public GlobalShader<ExposureHistogramResolveCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_BUFFER_SRV(uint32_t, HistogramCounts)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, AverageLuminanceOutput)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(ExposureHistogramClearCS, "/Engine/Passes/PostProcessing/Exposure/ExposureHistogramClear.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(ExposureHistogramBuildCS, "/Engine/Passes/PostProcessing/Exposure/ExposureHistogramBuild.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(ExposureHistogramResolveCS, "/Engine/Passes/PostProcessing/Exposure/ExposureHistogramResolve.hlsl", "main", Compute);

FrameGraphTextureHandle AddExposureHistogramPasses(FrameGraph& graph, const LitSceneColor& sceneColor)
{
	// Matches the fixed bin layout in ExposureHistogram.hlsli.
	constexpr std::uint32_t histogramBinCount = 512u;
	const auto histogramDesc = FrameGraphBufferDesc::Create("ExposureHistogram", histogramBinCount * sizeof(std::uint32_t), sizeof(std::uint32_t));
	const FrameGraphBufferHandle histogram = graph.CreateBuffer(histogramDesc);
	const FrameGraphTextureHandle averageLuminance = graph.CreateTexture({.Name = "ExposureAverageLuminance", .Extent = {1u, 1u}, .Format = PixelFormat::R32_Float});

	auto* clear = graph.AllocParameters<ExposureHistogramClearCS>();
	clear->HistogramCounts = histogram;
	graph.Dispatch<ExposureHistogramClearCS>(clear, {1u, 1u, 1u}, RhiQueueType::Compute);

	auto* build = graph.AllocParameters<ExposureHistogramBuildCS>();
	build->SceneColor = sceneColor.Texture;
	build->HistogramCounts = histogram;

	const auto buildGroupCount = ComputeDispatchDesc::Cover2D(sceneColor.Extent, 16u, 16u);
	graph.Dispatch<ExposureHistogramBuildCS>(build, buildGroupCount, RhiQueueType::Compute);

	auto* resolve = graph.AllocParameters<ExposureHistogramResolveCS>();
	resolve->HistogramCounts = histogram;
	resolve->AverageLuminanceOutput = averageLuminance;
	graph.Dispatch<ExposureHistogramResolveCS>(resolve, {1u, 1u, 1u}, RhiQueueType::Compute);

	return averageLuminance;
}
