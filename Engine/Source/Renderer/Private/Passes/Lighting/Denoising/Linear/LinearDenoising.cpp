// Averages the frames of an unchanged image, whose noise therefore falls with every frame until only the ground truth is left.

#include "Passes/Lighting/Denoising/Linear/LinearDenoising.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/FrameHistory.h"
#include "Passes/Lighting/Denoising/Linear/LinearDenoisingResources.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"

#include <optional>

class LinearDenoisingCS final : public GlobalShader<LinearDenoisingCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, LinearDenoisingCS)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, MeanColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousMeanColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, NoisyColor)
		SHADER_PARAMETER(float, FrameWeight)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(LinearDenoisingCS, "/Engine/Passes/Lighting/Denoising/Linear/LinearDenoising.hlsl", "main", Compute);

LitSceneColor AddLinearDenoisingPass(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& noisyColor)
{
	LinearDenoisingHistory& history = frame.History->LinearDenoising;
	const LinearDenoisingTextures textures = CreateLinearDenoisingTextures(graph, history, noisyColor.Extent);
	history.FrameCount = textures.bPreviousValid ? history.FrameCount + 1u : 1u;

	auto* parameters = graph.AllocParameters<LinearDenoisingCS>();
	parameters->MeanColor = textures.Mean;
	parameters->PreviousMeanColor = textures.PreviousMean;
	parameters->NoisyColor = noisyColor.Texture;
	parameters->FrameWeight = 1.0f / static_cast<float>(history.FrameCount);

	const auto groupCount = ComputeDispatchDesc::Cover2D(noisyColor.Extent, 8u, 8u);
	graph.Dispatch<LinearDenoisingCS>(parameters, groupCount);
	graph.QueueTextureExtraction(textures.Mean, &history.MeanColor);

	// Averaging jittered frames anti-aliases the image; a single frame still has its own offset.
	const std::optional<DirectX::XMFLOAT2> jitterNdc = textures.bPreviousValid ? std::nullopt : noisyColor.JitterNdc;
	return {.Texture = textures.Mean, .Extent = noisyColor.Extent, .JitterNdc = jitterNdc};
}
