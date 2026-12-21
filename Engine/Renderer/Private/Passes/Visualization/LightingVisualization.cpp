#include "Passes/Visualization/LightingVisualization.h"

#include "Frame/RenderFrame.h"
#include "Core/Public/Math/MathUtils.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "ShaderData/SceneShaderParameters.h"
#include "Passes/Visualization/LightingVisualizationShader.h"

void AddLightingVisualizationPass(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	const auto& lighting = resources.Transient.Lighting;
	auto& parameters = builder.AllocParameters<LightingVisualizationCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->GBufferBaseColor = resources.Transient.GBuffer.BaseColor;
	parameters->DirectDiffuse = lighting.DirectDiffuse;
	parameters->DirectSpecular = lighting.DirectSpecular;
	parameters->DirectSubsurface = lighting.DirectSubsurface;
	parameters->IndirectDiffuse = lighting.IndirectDiffuse;
	parameters->IndirectSpecular = lighting.IndirectSpecular;
	BindSceneShaderParameters(frame, parameters, resources);

	const std::uint32_t groupCountX = MathUtils::DivideRoundUp(sceneExtent.Width, 8u);
	const std::uint32_t groupCountY = MathUtils::DivideRoundUp(sceneExtent.Height, 8u);

	builder.Dispatch<LightingVisualizationCS>(parameters, ComputeDispatchDesc{groupCountX, groupCountY, 1u});
}
