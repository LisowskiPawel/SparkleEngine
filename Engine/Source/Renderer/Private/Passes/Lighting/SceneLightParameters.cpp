// Binds the same lights and primary lighting settings for opaque and transparent surfaces.

#include "Passes/Lighting/SceneLightParameters.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/DirectLightingSettings.h"
#include "Passes/Lighting/Shadows/ShadowSettings.h"
#include "Scene/GpuScene/GpuSceneBuffers.h"

void BindSceneLights(FrameGraph& graph, SceneLightParameters& parameters, const GpuSceneLightBufferViews& lights)
{
	parameters.SceneLighting = lights.Uniform;
	parameters.DirectionalLights = graph.RegisterExternalBuffer(lights.DirectionalLights, "DirectionalLights");
	parameters.PointLights = graph.RegisterExternalBuffer(lights.PointLights, "PointLights");
	parameters.SpotLights = graph.RegisterExternalBuffer(lights.SpotLights, "SpotLights");
	parameters.RectLights = graph.RegisterExternalBuffer(lights.RectLights, "RectLights");

	parameters.DirectLightingEvaluateDiffuse = CVarDirectDiffuse.Get() ? 1u : 0u;
	parameters.DirectLightingEvaluateSpecular = CVarDirectSpecular.Get() ? 1u : 0u;
	parameters.DirectLightingEvaluateSubsurface = CVarDirectSubsurface.Get() ? 1u : 0u;
	parameters.DirectLightingEvaluateShadows = IsDirectShadowsActive() ? 1u : 0u;
}
