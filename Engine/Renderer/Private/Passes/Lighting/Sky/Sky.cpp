#include "Passes/Lighting/Sky/Sky.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/Sky/SkyShader.h"
#include "ShaderData/SceneShaderParameters.h"

ConsoleVariable<bool> CVarSkyEnabled("r.Sky.Enabled", true, "Render the sky and evaluate its environment illumination.");

void AddSkyPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	if (!CVarSkyEnabled.Get())
	{
		return;
	}
	auto& parameters = graph.AllocParameters<SkyCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->SceneDepth = resources.Transient.Scene.SceneDepth;
	BindSceneShaderParameters(frame, parameters, resources);

	graph.Dispatch<SkyCS>(parameters, ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u));
}
