#include "PCH.h"

#include "Scene/Preparation/RenderScenePreparationInputResolver.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Meshes/GpuMesh.h"
#include "Meshes/GpuMeshCache.h"
#include "Passes/Lighting/Sky/Sky.h"
#include "Scene/Materials/MaterialHandleResolver.h"
#include "Scene/Geometry/MeshRenderingControls.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "Scene/RenderScene.h"
#include "ShaderData/MeshInstanceShaderData.h"
#include "Textures/RendererTexture.h"
#include "Textures/TextureCache.h"

#include <cstdint>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderPreparationInputResolverLogger, "Renderer.RenderScenePreparationInputResolver");

static PreparedRenderPrimitive ResolvePrimitive(
	const RenderScene& scene,
	const GpuMeshCache& gpuMeshCache,
	const RenderPrimitive& primitive,
	std::uint32_t materialGeneration,
	const PreparedRenderScene& preparedScene)
{
	if (!primitive.Dynamic.Object.IsValid() || !primitive.Static.Mesh.IsValid())
	{
		Diagnostics::Fatal(g_renderPreparationInputResolverLogger, __FILE__, __LINE__, "Render scene primitive contains an invalid primitive or mesh identity.");
	}

	const GpuMesh* gpuMesh = gpuMeshCache.Resolve(primitive.GpuMesh);
	if (gpuMesh == nullptr || !gpuMesh->IsValid())
	{
		Diagnostics::Fatal(g_renderPreparationInputResolverLogger, __FILE__, __LINE__, "Resident render scene primitive has no GPU mesh.");
	}

	const std::uint32_t materialSlot = MaterialHandleResolver::ResolveSlot(primitive.Static.Material, materialGeneration, preparedScene.materials.size());
	const MaterialData& material = preparedScene.materials[materialSlot];

	MeshDraw draw;
	draw.Transform = {.WorldMatrix = primitive.Dynamic.WorldMatrix, .PreviousWorldMatrix = scene.ResolvePreviousWorldMatrix(primitive)};
	draw.MaterialSlot = materialSlot;
	draw.Source.GpuSceneSlot = primitive.Object.GetValue();
	draw.Source.MeshAssetId = primitive.Static.Mesh.GetAssetId();
	draw.Source.MeshGeneration = primitive.Static.Mesh.GetGeneration();
	draw.Skinning.SkeletonAssetId = primitive.Static.SkeletonAssetId;
	draw.Skinning.JointMatrixOffset = kInvalidMeshInstanceJointMatrixOffset;
	draw.Geometry.MeshKind = primitive.Static.MeshKind;
	draw.Geometry.Mesh = primitive.GpuMesh;
	draw.Geometry.LocalBoundsMin = gpuMesh->GetLocalBounds().Min;
	draw.Geometry.LocalBoundsMax = gpuMesh->GetLocalBounds().Max;
	draw.Geometry.bHasLocalBounds = gpuMesh->GetLocalBounds().bValid;

	return PreparedRenderPrimitive{
		.Object = primitive.Object,
		.Draw = draw,
		.Material = material.gpuHandle,
		.InstanceGroupIndex = primitive.Static.InstanceGroupIndex,
		.MaterialAlphaMode = material.shaderData.AlphaMode
	};
}

static void ResolvePrimitives(const RenderScene& scene, const GpuMeshCache& gpuMeshCache, PreparedRenderScene& output)
{
	for (const RenderPrimitive& primitive : scene.GetPrimitives())
	{
		if (!primitive.Dynamic.bVisible || !primitive.bGpuMeshResident || !IsMeshRenderingEnabled(primitive.Static.MeshKind))
		{
			continue;
		}
		output.primitives.push_back(ResolvePrimitive(scene, gpuMeshCache, primitive, scene.GetMaterials().Generation, output));
	}
}

static void ResolveSky(const RenderScene& scene, const TextureCache& textureCache, PreparedRenderScene& preparedScene)
{
	static const SceneSkyDesc defaultSky;
	const SceneSkyDesc& sky = scene.GetSky() ? *scene.GetSky() : defaultSky;
	const auto* skyTexture = textureCache.ResolveTextureOrDefault(sky.texturePath, DefaultTexture::Sky);
	if (skyTexture == nullptr || !*skyTexture)
	{
		Diagnostics::Fatal(g_renderPreparationInputResolverLogger, __FILE__, __LINE__, "Scene sky texture is unavailable.");
	}
	preparedScene.sky = {
		.texture = skyTexture,
		.color = sky.color,
		.brightness = sky.brightness,
		.bEnabled = sky.bEnabled && CVarSkyEnabled.Get()
	};
}

void ResolveRenderScenePreparationInputs(RenderScene& scene, const GpuMeshCache& gpuMeshCache, const TextureCache& textureCache, PreparedRenderScene& output)
{
	output.structuralRevision = scene.GetStructuralRevision();
	output.materialRevision = scene.GetMaterialRevision();
	scene.BuildMaterials(output);
	ResolveSky(scene, textureCache, output);
	ResolvePrimitives(scene, gpuMeshCache, output);
}
