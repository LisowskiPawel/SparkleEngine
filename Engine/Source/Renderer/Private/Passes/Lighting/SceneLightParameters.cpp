// Binds the light tables that the frame holds for its shaders.

#include "Passes/Lighting/SceneLightParameters.h"

#include "Passes/Lighting/EmissiveTriangles/EmissiveTriangleLightPasses.h"
#include "Passes/RenderFrame.h"
#include "Passes/SceneGraphResources.h"

void BindSceneLights(SceneLightParameters& parameters, const RenderFrame& frame, const SceneGraphResources& scene, const EmissiveTriangleLightHandles& emissiveTriangles)
{
	const GpuSceneLightBufferHandles& lights = scene.Buffers.Lighting;
	parameters.SceneLighting = frame.Scene.GpuBuffers.Lighting.Uniform;
	parameters.DirectionalLights = lights.DirectionalLights;
	parameters.PointLights = lights.PointLights;
	parameters.SpotLights = lights.SpotLights;
	parameters.RectLights = lights.RectLights;
	parameters.EmissiveTriangles = emissiveTriangles.Triangles;
	parameters.EmissiveTrianglePowerSums = emissiveTriangles.PowerSums;
	parameters.EmissiveBlockPowerSums = emissiveTriangles.BlockPowerSums;
}
