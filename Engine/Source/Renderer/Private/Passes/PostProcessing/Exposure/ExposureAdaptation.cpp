// Meters the lit scene and computes the exposure used for display and adaptation on the next frame.

#include "Passes/PostProcessing/Exposure/ExposureAdaptation.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/FrameHistory.h"
#include "Passes/PostProcessing/Exposure/ExposureHistogram.h"
#include "Passes/PostProcessing/Exposure/ExposureResources.h"
#include "Passes/PostProcessing/Exposure/ExposureSettings.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "ShaderData/FrameUniformData.h"

class ExposureAdaptationCS final : public GlobalShader<ExposureAdaptationCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, ExposureAdaptationCS)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, ExposureTexture)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousExposureTexture)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, AverageLuminance)
		SHADER_PARAMETER(std::uint32_t, ExposureMode)
		SHADER_PARAMETER(std::uint32_t, ExposureHistoryValid)
		SHADER_PARAMETER(float, ManualEv100)
		SHADER_PARAMETER(float, ExposureCompensation)
		SHADER_PARAMETER(float, ExposureTargetLuminance)
		SHADER_PARAMETER(float, MinimumEv100)
		SHADER_PARAMETER(float, MaximumEv100)
		SHADER_PARAMETER(float, ExposureAdaptationSpeedUp)
		SHADER_PARAMETER(float, ExposureAdaptationSpeedDown)
		SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(ExposureAdaptationCS, "/Engine/Passes/PostProcessing/Exposure/ExposureAdaptation.hlsl", "main", Compute);

static void BindExposureSettings(ExposureAdaptationCS::Parameters& parameters, const ViewportExposureOverrides& overrides)
{
	const EngineExposureSettings settings = ResolveExposureSettings(overrides);
	parameters.ExposureMode = static_cast<std::uint32_t>(settings.Mode);
	parameters.ManualEv100 = settings.ManualEv100;
	parameters.ExposureCompensation = settings.Compensation;
	parameters.ExposureTargetLuminance = settings.TargetLuminance;
	parameters.MinimumEv100 = settings.MinimumEv100;
	parameters.MaximumEv100 = settings.MaximumEv100;
	parameters.ExposureAdaptationSpeedUp = settings.AdaptationSpeedUp;
	parameters.ExposureAdaptationSpeedDown = settings.AdaptationSpeedDown;
}

FrameGraphTextureHandle AddExposureAdaptationPass(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& sceneColor)
{
	const FrameGraphTextureHandle averageLuminance = AddExposureHistogramPasses(graph, sceneColor);
	PooledResourceRef& history = frame.History->Exposure;
	const ExposureTextures textures = CreateExposureTextures(graph, history);

	auto* parameters = graph.AllocParameters<ExposureAdaptationCS>();
	parameters->ExposureTexture = textures.Current;
	parameters->PreviousExposureTexture = textures.Previous;
	parameters->AverageLuminance = averageLuminance;
	parameters->ExposureHistoryValid = textures.bPreviousValid ? 1u : 0u;
	parameters->Frame = BuildFrameUniformData(frame.FrameId, frame.UnscaledDelta);
	BindExposureSettings(*parameters, frame.View.exposureOverrides);

	graph.Dispatch<ExposureAdaptationCS>(parameters, {1u, 1u, 1u}, RhiQueueType::Compute);
	graph.QueueTextureExtraction(textures.Current, &history);
	return textures.Current;
}
