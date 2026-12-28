// Fills the inputs of the shaders that trace light paths from the frame and the settings.

#include "Passes/Lighting/PathTracing/PathLightingParameters.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/PathTracing/PathLightingSettings.h"
#include "Passes/Lighting/Shadows/ShadowSettings.h"
#include "Passes/RenderFrame.h"
#include "Scene/Materials/MaterialEmissionSettings.h"

void BindPathLighting(FrameGraph& graph, PathLightingParameters& parameters, const RenderFrame& frame)
{
	parameters.Camera = BuildViewShaderParameters(frame.View);
	BindSceneLights(graph, parameters.Lights, frame.Scene.GpuBuffers.Lighting);
	BindSky(graph, parameters.Environment, frame.Scene.Sky);
	BindRayTracingScene(graph, parameters.Tracing, frame.Scene);
	parameters.EmissiveEnabled = CVarEmissiveEnabled.Get() ? 1u : 0u;

	// A scene without mesh instances has nothing to trace.
	parameters.RayTracedShadowsEnabled = frame.Scene.Geometry.MeshInstances.empty() ? 0u : 1u;
	parameters.RayTracedShadowMaxDistance = CVarRayTracedShadowMaxDistance.Get();

	parameters.PathBounceCount = CVarPathBounceCount.Get();
	parameters.PathEvaluateDiffuse = CVarIndirectDiffuse.Get() ? 1u : 0u;
	parameters.PathEvaluateSpecular = CVarIndirectSpecular.Get() ? 1u : 0u;
	parameters.PathTraceShadows = CVarIndirectShadows.Get() ? 1u : 0u;
}
