// Traces the camera rays through the transparent surfaces in front of the opaque scene.

#include "Passes/Transparency/RayTracedTransparency.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/PathTracing/PathLightingParameters.h"
#include "Passes/RayTracing/RayTracingMaterialPipeline.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "ShaderData/FrameUniformData.h"

class RayTracedTransparencyCS final : public GlobalShader<RayTracedTransparencyCS>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;

	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, RayTracedTransparencyCS)
		SHADER_PARAMETER_STRUCT_INCLUDE(PathLightingParameters, Lighting)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SceneColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneDepth)
		SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(RayTracedTransparencyCS, "/Engine/Passes/Transparency/RayTracedTransparency.hlsl", "main", Compute);

void AddRayTracedTransparencyPass(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer, FrameGraphTextureHandle sceneColor)
{
	auto* parameters = graph.AllocParameters<RayTracedTransparencyCS>();
	parameters->SceneColor = sceneColor;
	parameters->Frame = BuildFrameUniformData(frame.FrameId, frame.UnscaledDelta);
	parameters->SceneDepth = gbuffer.SceneDepth;
	BindPathLighting(graph, parameters->Lighting, frame);

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.RenderExtent, 8u, 8u);
	graph.Dispatch<RayTracedTransparencyCS>(parameters, groupCount);
}
