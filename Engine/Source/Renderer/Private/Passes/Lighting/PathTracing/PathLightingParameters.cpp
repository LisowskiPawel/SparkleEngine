// Fills the inputs of the shaders that trace light paths from the frame and the settings.

#include "Passes/Lighting/PathTracing/PathLightingParameters.h"

#include "FrameGraph/FrameGraph.h"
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

	const auto& buffers = frame.Scene.GpuBuffers;
	const auto hits = RegisterRayTracingHitBuffers(graph, buffers.RayTracing);
	parameters.SceneTlas = RegisterSceneTlas(graph, frame);
	parameters.RayTracingHitVertices = hits.Vertices;
	parameters.RayTracingHitIndices = hits.Indices;
	parameters.RayTracingHitInstances = hits.Instances;
	parameters.SkinInfluences = hits.SkinInfluences;
	parameters.MeshInstances = graph.RegisterExternalBuffer(buffers.Geometry.MeshInstances, "MeshInstances");
	parameters.JointMatrices = graph.RegisterExternalBuffer(buffers.Geometry.JointMatrices, "JointMatrices");
	parameters.SceneMaterials = graph.RegisterExternalBuffer(buffers.Materials, "SceneMaterials");
	parameters.MaterialTextureTable = frame.Scene.MaterialTable->GetTextureTable();
	parameters.EmissiveEnabled = CVarEmissiveEnabled.Get() ? 1u : 0u;

	BindSceneLights(graph, parameters, frame.Scene.GpuBuffers.Lighting);
	parameters.Sky = MakeSkyUniformData(frame.Scene.Sky);
	RegisterSkyTextures(graph, frame.Scene.Sky, parameters.SkyTexture, parameters.SecondSkyTexture);

	// A scene without mesh instances has nothing to trace.
	parameters.RayTracedShadowsEnabled = frame.Scene.MeshInstances.empty() ? 0u : 1u;
	parameters.RayTracedShadowMaxDistance = CVarRayTracedShadowMaxDistance.Get();

	parameters.PathBounceCount = CVarPathBounceCount.Get();
	parameters.PathEvaluateDiffuse = CVarIndirectDiffuse.Get() ? 1u : 0u;
	parameters.PathEvaluateSpecular = CVarIndirectSpecular.Get() ? 1u : 0u;
	parameters.PathTraceShadows = CVarIndirectShadows.Get() ? 1u : 0u;
}
