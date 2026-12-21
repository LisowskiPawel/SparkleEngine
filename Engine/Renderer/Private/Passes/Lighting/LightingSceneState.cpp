#include "Passes/Lighting/LightingSceneState.h"

#include "Core/Public/Hash/HashUtils.h"
#include "Passes/Lighting/LightingStateHash.h"
#include "Textures/RendererTexture.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "Scene/Materials/MaterialEmissionControls.h"

#include <cstdint>

template <typename TRange> static std::uint64_t AppendCount(std::uint64_t hash, const TRange& values) noexcept
{
	return Hash::ContinueFnv1a64Value(hash, static_cast<std::uint64_t>(values.size()));
}

template <typename TLight> static std::uint64_t AppendLightsState(std::uint64_t hash, const RenderLightCollection<TLight>& lights) noexcept
{
	hash = Hash::ContinueFnv1a64Value(hash, static_cast<std::uint64_t>(lights.size()));
	for (std::size_t index = 0; index < lights.size(); ++index)
	{
		const RenderObjectId object = lights.GetObject(index);
		hash = Hash::ContinueFnv1a64Value(hash, object.GetValue());
		hash = Hash::ContinueFnv1a64Value(hash, object.GetGeneration());
		hash = Hash::ContinueFnv1a64Value(hash, lights[index]);
	}
	return hash;
}

static std::uint64_t AppendMeshState(std::uint64_t hash, const MeshDraw& draw) noexcept
{
	hash = LightingStateHash::AppendMatrix(hash, draw.Transform.WorldMatrix);
	hash = Hash::ContinueFnv1a64Value(hash, draw.MaterialSlot);
	hash = Hash::ContinueFnv1a64Value(hash, draw.Skinning.SkeletonAssetId);
	hash = Hash::ContinueFnv1a64Value(hash, draw.Skinning.JointMatrixOffset);
	hash = Hash::ContinueFnv1a64Value(hash, draw.Geometry.MeshKind);
	hash = Hash::ContinueFnv1a64Value(hash, draw.Source.MeshAssetId);
	hash = Hash::ContinueFnv1a64Value(hash, draw.Source.MeshGeneration);
	return Hash::ContinueFnv1a64Value(hash, draw.Geometry.Mesh.Value);
}

static std::uint64_t AppendMaterialState(std::uint64_t hash, const MaterialData& material) noexcept
{
	hash = Hash::ContinueFnv1a64Value(hash, material.shaderData);
	hash = LightingStateHash::AppendBool(hash, material.bDoubleSided);
	hash = Hash::ContinueFnv1a64Value(hash, material.gpuHandle.Index);
	return Hash::ContinueFnv1a64Value(hash, material.gpuHandle.Generation);
}

static std::uint64_t AppendSkyState(std::uint64_t hash, const RenderSkyData& sky) noexcept
{
	hash = LightingStateHash::AppendBool(hash, sky.bEnabled);
	hash = LightingStateHash::AppendFloat3(hash, sky.color);
	hash = Hash::ContinueFnv1a64Value(hash, sky.brightness);
	hash = LightingStateHash::AppendBool(hash, sky.HasTexture());
	if (!sky.HasTexture())
	{
		return hash;
	}

	return Hash::ContinueFnv1a64Value(hash, sky.texture->ShaderResourceView.Value);
}

static std::uint64_t HashGeometryState(const PreparedRenderScene& scene) noexcept
{
	std::uint64_t geometry = Hash::kFnv64OffsetBasis;
	geometry = AppendCount(geometry, scene.primitives);
	for (const PreparedRenderPrimitive& primitive : scene.primitives)
	{
		geometry = AppendMeshState(geometry, primitive.Draw);
	}
	return Hash::FinalizeFnv1a64(geometry);
}

static std::uint64_t HashDeformationState(const PreparedRenderScene& scene) noexcept
{
	std::uint64_t deformation = Hash::kFnv64OffsetBasis;
	deformation = AppendCount(deformation, scene.jointMatrices);
	for (const DirectX::XMFLOAT4X4& jointMatrix : scene.jointMatrices)
	{
		deformation = LightingStateHash::AppendMatrix(deformation, jointMatrix);
	}
	return Hash::FinalizeFnv1a64(deformation);
}

static std::uint64_t HashMaterialState(const PreparedRenderScene& scene) noexcept
{
	std::uint64_t materials = Hash::kFnv64OffsetBasis;
	materials = LightingStateHash::AppendBool(materials, CVarEmissiveEnabled.Get());
	materials = AppendCount(materials, scene.materials);
	for (const MaterialData& material : scene.materials)
	{
		materials = AppendMaterialState(materials, material);
	}
	materials = Hash::ContinueFnv1a64Value(materials, scene.materialTextureTable.Binding.Table.Value);
	materials = Hash::ContinueFnv1a64Value(materials, scene.materialTextureTable.DescriptorCount);
	materials = Hash::ContinueFnv1a64Value(materials, scene.materialTextureTable.Generation);
	return Hash::FinalizeFnv1a64(materials);
}

static std::uint64_t HashLightsState(const PreparedRenderScene& scene) noexcept
{
	std::uint64_t lights = Hash::kFnv64OffsetBasis;
	lights = AppendLightsState(lights, scene.directionalLights);
	lights = AppendLightsState(lights, scene.pointLights);
	lights = AppendLightsState(lights, scene.spotLights);
	lights = AppendLightsState(lights, scene.rectLights);
	return Hash::FinalizeFnv1a64(lights);
}

std::uint64_t BuildLightingSceneInvalidationHash(const PreparedRenderScene& scene) noexcept
{
	const std::uint64_t environment = Hash::FinalizeFnv1a64(AppendSkyState(Hash::kFnv64OffsetBasis, scene.sky));
	std::uint64_t hash = Hash::kFnv64OffsetBasis;
	hash = Hash::ContinueFnv1a64Value(hash, HashGeometryState(scene));
	hash = Hash::ContinueFnv1a64Value(hash, HashDeformationState(scene));
	hash = Hash::ContinueFnv1a64Value(hash, HashMaterialState(scene));
	hash = Hash::ContinueFnv1a64Value(hash, HashLightsState(scene));
	hash = Hash::ContinueFnv1a64Value(hash, environment);
	return Hash::FinalizeFnv1a64(hash);
}
