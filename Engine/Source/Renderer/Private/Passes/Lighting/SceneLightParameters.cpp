// Binds the light tables that the frame holds for its shaders.

#include "Passes/Lighting/SceneLightParameters.h"

#include "FrameGraph/FrameGraph.h"
#include "Scene/GpuScene/GpuSceneBuffers.h"

void BindSceneLights(FrameGraph& graph, SceneLightParameters& parameters, const GpuSceneLightBufferViews& lights)
{
	parameters.SceneLighting = lights.Uniform;
	parameters.DirectionalLights = graph.RegisterExternalBuffer(lights.DirectionalLights, "DirectionalLights");
	parameters.PointLights = graph.RegisterExternalBuffer(lights.PointLights, "PointLights");
	parameters.SpotLights = graph.RegisterExternalBuffer(lights.SpotLights, "SpotLights");
	parameters.RectLights = graph.RegisterExternalBuffer(lights.RectLights, "RectLights");
}
