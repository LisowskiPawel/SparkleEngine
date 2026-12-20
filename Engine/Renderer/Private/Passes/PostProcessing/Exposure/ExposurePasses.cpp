#include "../../../PCH.h"
#include "Passes/PostProcessing/Exposure/ExposurePasses.h"

#include "Frame/RenderFrame.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Passes/PostProcessing/Exposure/ExposureAdaptation.h"
#include "Passes/PostProcessing/Exposure/ExposureMeteringPasses.h"

void AddExposurePasses(FrameGraphBuilder& builder, const RenderFrame& frame, const RenderFrameGraphSettings& settings, const RenderFrameGraphResources& resources)
{
	const auto sceneColor = resources.Transient.Scene.SceneColor;
	auto moments = FrameGraphTextureHandle::Invalid();
	switch (settings.ExposureMeteringMethod)
	{
		case EngineExposureMeteringMethod::Histogram:
			moments = AddExposureHistogramPasses(builder, sceneColor, settings.RenderExtent);
			break;

		case EngineExposureMeteringMethod::DownsamplePyramid:
			moments = AddExposureDownsamplePasses(builder, sceneColor, settings.RenderExtent);
			break;
		default:
			throw Diagnostics::Error("Exposure graph construction received an invalid metering method.");
	}

	AddExposureAdaptationPass(builder, frame, moments, resources);
}
