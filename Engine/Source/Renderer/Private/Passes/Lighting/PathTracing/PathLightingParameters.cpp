// Fills the inputs of the shaders that trace light paths from the frame and the settings.

#include "Passes/Lighting/PathTracing/PathLightingParameters.h"

#include "Passes/Lighting/PathTracing/PathLightingSettings.h"
#include "Passes/Lighting/Shadows/ShadowSettings.h"
#include "Passes/Lighting/Sky/Sky.h"
#include "Passes/RayTracing/RayTracingScenePass.h"
#include "Scene/Materials/MaterialEmissionSettings.h"

void BindPathLighting(FrameGraph& graph, PathLightingParameters& parameters, const RenderFrame& frame)
{
	parameters.View = frame.View.Uniform;
	parameters.ViewCamera = frame.View.CameraUniform;
	parameters.ViewTemporal = frame.View.TemporalUniform;

	BindRayTracingScene(graph, parameters, frame);
	parameters.EmissiveEnabled = CVarEmissiveEnabled.Get() ? 1u : 0u;

	BindSceneLights(graph, parameters, frame.Scene.GpuBuffers.Lighting);
	BindSky(graph, parameters, frame.Scene.Sky);

	// A scene without mesh instances has nothing to trace.
	parameters.RayTracedShadowsEnabled = frame.Scene.MeshInstances.empty() ? 0u : 1u;
	parameters.RayTracedShadowMaxDistance = CVarRayTracedShadowMaxDistance.Get();

	parameters.PathBounceCount = CVarPathBounceCount.Get();
	parameters.PathEvaluateDiffuse = CVarIndirectDiffuse.Get() ? 1u : 0u;
	parameters.PathEvaluateSpecular = CVarIndirectSpecular.Get() ? 1u : 0u;
	parameters.PathTraceShadows = CVarIndirectShadows.Get() ? 1u : 0u;
}
