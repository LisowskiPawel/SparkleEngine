// Binds the light tables that the frame holds for its shaders.

#include "Passes/Lighting/SceneLightParameters.h"

#include "Passes/RenderFrame.h"
#include "Passes/SceneGraphResources.h"

void BindSceneLights(SceneLightParameters& parameters, const RenderFrame& frame, const SceneGraphResources& scene)
{
	const GpuSceneLightBufferHandles& lights = scene.Buffers.Lighting;
	parameters.SceneLighting = frame.Scene.GpuBuffers.Lighting.Uniform;
	parameters.DirectionalLights = lights.DirectionalLights;
	parameters.PointLights = lights.PointLights;
	parameters.SpotLights = lights.SpotLights;
	parameters.RectLights = lights.RectLights;
}
