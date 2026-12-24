#include "Passes/PostProcessing/Exposure/ExposureAdaptation.h"

#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/PostProcessing/Exposure/ExposureShader.h"
#include "ShaderData/FrameUniformData.h"
#include "View/RenderView.h"

void AddExposureAdaptationPass(FrameGraph& graph, const RenderFrame& frame, FrameGraphTextureHandle luminanceMoments, const RenderFrameGraphResources& resources)
{
	auto& parameters = graph.AllocParameters<ExposureCS>();
	parameters->LuminanceMoments = luminanceMoments;
	parameters->PreviousExposureTexture = resources.History.Exposure.Previous;
	parameters->ExposureHistoryTexture = resources.History.Exposure.Current;
	parameters->ExposureTexture = resources.Transient.Exposure;

	const EngineExposureSettings& exposure = frame.View.displaySettings.Exposure;
	parameters->ExposureMode = static_cast<std::uint32_t>(exposure.Mode);
	parameters->ExposureHistoryValid = graph.IsTextureHistoryValid(resources.History.Exposure) ? 1u : 0u;
	parameters->ManualExposure = exposure.ManualExposure;
	parameters->ExposureCompensation = exposure.Compensation;
	parameters->ExposureTargetLuminance = exposure.TargetLuminance;
	parameters->ExposureMin = exposure.Minimum;
	parameters->ExposureMax = exposure.Maximum;
	parameters->ExposureAdaptationSpeedUp = exposure.AdaptationSpeedUp;
	parameters->ExposureAdaptationSpeedDown = exposure.AdaptationSpeedDown;

	parameters->Frame = BuildFrameUniformData(frame.FrameId, frame.UnscaledDelta);

	graph.Dispatch<ExposureCS>(parameters, ComputeDispatchDesc{1u, 1u, 1u}, ERhiQueueType::Compute);
}
