#include "Passes/Lighting/Sky/Sky.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Lighting/Sky/SkyShader.h"
#include "ShaderData/SceneShaderParameters.h"

ConsoleVariable<bool> CVarSkyEnabled("r.Sky.Enabled", true, "Render the sky and evaluate its environment illumination.");

void AddSkyPass(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	if (!CVarSkyEnabled.Get())
	{
		return;
	}
	auto& parameters = builder.AllocParameters<SkyCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->SceneDepth = resources.Transient.Scene.SceneDepth;
	BindSceneShaderParameters(frame, parameters, resources);

	builder.Dispatch<SkyCS>(parameters, ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u));
}
