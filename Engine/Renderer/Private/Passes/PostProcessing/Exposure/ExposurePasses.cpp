#include "Passes/PostProcessing/Exposure/ExposurePasses.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Passes/PostProcessing/Exposure/ExposureAdaptation.h"
#include "Passes/PostProcessing/Exposure/ExposureMeteringPasses.h"

void AddExposurePasses(FrameGraph& graph, const RenderFrame& frame, const RenderFrameGraphSettings& settings, const RenderFrameGraphResources& resources)
{
	const auto sceneColor = resources.Transient.Scene.SceneColor;
	FrameGraphTextureHandle moments;
	switch (settings.ExposureMeteringMethod)
	{
		case EngineExposureMeteringMethod::Histogram:
			moments = AddExposureHistogramPasses(graph, sceneColor, settings.RenderExtent);
			break;

		case EngineExposureMeteringMethod::DownsamplePyramid:
			moments = AddExposureDownsamplePasses(graph, sceneColor, settings.RenderExtent);
			break;
		default:
			throw Diagnostics::Error("Exposure graph construction received an invalid metering method.");
	}

	AddExposureAdaptationPass(graph, frame, moments, resources);
}
