// Fills the inputs of the shaders that trace light paths from the frame and the settings.

#include "Passes/Lighting/PathTracing/PathLightingParameters.h"

#include "Passes/Lighting/PathTracing/PathLightingSettings.h"
#include "Passes/Lighting/Shadows/ShadowSettings.h"
#include "Passes/SceneGraphResources.h"
#include "Scene/Materials/MaterialEmissionSettings.h"

void BindPathLighting(PathLightingParameters& parameters, const RenderFrame& frame, const SceneGraphResources& sceneResources, const EmissiveTriangleLightHandles& emissiveTriangles)
{
	parameters.View = frame.View.uniform;
	parameters.ViewCamera = frame.View.cameraUniform;
	parameters.ViewTemporal = frame.View.temporalUniform;

	const GpuSceneFrameGraphBuffers& scene = sceneResources.Buffers;
	parameters.SceneTlas = sceneResources.Tlas;
	parameters.RayTracingHitVertices = scene.RayTracing.Vertices;
	parameters.RayTracingHitIndices = scene.RayTracing.Indices;
	parameters.RayTracingHitInstances = scene.RayTracing.Instances;
	parameters.SkinInfluences = scene.RayTracing.SkinInfluences;
	parameters.MeshInstances = scene.Geometry.MeshInstances;
	parameters.JointMatrices = scene.Geometry.JointMatrices;
	parameters.SceneMaterials = scene.Materials;
	parameters.MaterialTextureTable = frame.Scene.MaterialTable->GetTextureTable();
	parameters.EmissiveEnabled = CVarEmissiveEnabled.Get() ? 1u : 0u;

	BindSceneLights(parameters, frame, sceneResources, emissiveTriangles);
	parameters.EmissiveTriangleOffsets = scene.EmissiveTriangles.Offsets;
	parameters.Sky = MakeSkyUniformData(frame.Scene.Sky);
	parameters.SkyTexture = sceneResources.Sky;
	parameters.SecondSkyTexture = sceneResources.SecondSky;

	// A scene without mesh instances has nothing to trace.
	parameters.RayTracedShadowsEnabled = frame.Scene.MeshInstances.empty() ? 0u : 1u;
	parameters.RayTracedShadowMaxDistance = CVarRayTracedShadowMaxDistance.Get();

	parameters.PathBounceCount = ResolvePathBounceCount();
	parameters.PathEvaluateDiffuse = CVarIndirectDiffuse.Get() ? 1u : 0u;
	parameters.PathEvaluateSpecular = CVarIndirectSpecular.Get() ? 1u : 0u;
	parameters.PathTraceShadows = CVarIndirectShadows.Get() ? 1u : 0u;
}
