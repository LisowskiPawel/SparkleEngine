#include "Passes/Lighting/Sky/Sky.h"

#include "Passes/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/Sky/SkyShader.h"
#include "Passes/SceneShaderParameters.h"
#include "Scene/LightRenderingControls.h"

void AddSkyPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	if (!IsSkyRenderingEnabled())
	{
		return;
	}
	auto& parameters = graph.AllocParameters<SkyCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->SceneDepth = resources.Transient.Scene.SceneDepth;
	BindSceneShaderParameters(frame, parameters, resources);

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<SkyCS>(parameters, groupCount);
}
