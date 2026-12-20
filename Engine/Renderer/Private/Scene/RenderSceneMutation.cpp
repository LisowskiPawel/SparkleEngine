#include "Scene/RenderScene.h"

#include "Meshes/GpuMeshCache.h"
#include "Textures/TextureCache.h"
#include "Scene/GpuScene/GpuSceneSlotAllocator.h"
#include "Scene/GpuScene/RenderGpuScene.h"
#include "Scene/RayTracing/RenderRayTracingScene.h"

#include <algorithm>
#include <utility>

void RenderScene::PromoteResidentGpuMeshes() noexcept
{
	bool bChanged = false;
	for (RenderPrimitive& primitive : m_primitives)
	{
		if (!primitive.GpuMesh)
		{
			primitive.GpuMesh = m_gpuMeshCache->Request(primitive.Static.Mesh);
		}

		if (!primitive.bGpuMeshResident && m_gpuMeshCache->Resolve(primitive.GpuMesh) != nullptr)
		{
			primitive.bGpuMeshResident = true;
			bChanged = true;
		}
	}

	if (bChanged)
	{
		++m_structuralRevision;
		m_renderRayTracingScene->SynchronizeShaderTablePlan(m_primitives, m_materials);
	}

	RetainReferencedGpuMeshes();
}

void RenderScene::ApplyValidatedDelta(const RenderSceneDelta& delta)
{
	if (delta.bResetScene)
	{
		ResetSceneStorage();
		ApplyCreates(delta.Creates);
	}
	UpdateSceneRevisions(delta);
	for (const auto& update : delta.MaterialUpdates)
	{
		FindMutable(update.Object)->Static.Material = update.Material;
	}
	PublishResources(delta);
	RetainReferencedGpuMeshes();
	SynchronizeRayTracingScene(delta);

	m_sceneGeneration = delta.SceneGeneration;
	m_sequenceNumber = delta.SequenceNumber;
}

void RenderScene::SynchronizeRayTracingScene(const RenderSceneDelta& delta)
{
	if (delta.bResetScene || !delta.MaterialUpdates.empty())
	{
		m_renderRayTracingScene->SynchronizeShaderTablePlan(m_primitives, m_materials);
	}
}

void RenderScene::ResetSceneStorage()
{
	m_textureCache->UnloadSceneTextures();
	m_renderGpuScene->Reset();
	m_renderRayTracingScene->Clear();
	for (const RenderPrimitive& primitive : m_primitives)
	{
		m_gpuSceneSlots->Retire(primitive.GpuSceneSlot);
	}
	m_primitives.clear();
	ResetContinuity();
}

void RenderScene::UpdateSceneRevisions(const RenderSceneDelta& delta) noexcept
{
	const bool bTopologyOrMaterialsChanged = delta.bResetScene || !delta.MaterialUpdates.empty();
	if (bTopologyOrMaterialsChanged || delta.Sky.bPublished)
	{
		++m_structuralRevision;
	}
	if (delta.Materials)
	{
		++m_materialRevision;
	}
}

void RenderScene::ApplyDynamic(RenderSceneDynamicData&& dynamic) noexcept
{
	for (const RenderObjectDynamicData& dynamicPrimitive : dynamic.Objects)
	{
		RenderPrimitive* primitive = FindMutable(dynamicPrimitive.Object);
		if (primitive != nullptr)
		{
			primitive->Dynamic = dynamicPrimitive;
		}
	}
	m_lights = std::move(dynamic.Lights);
	m_jointMatrixRanges = std::move(dynamic.JointMatrixRanges);
	m_jointMatrices = std::move(dynamic.JointMatrices);
}

void RenderScene::ApplyCreates(std::span<const RenderObjectCreate> creates)
{
	m_primitives.reserve(creates.size());
	for (const auto& create : creates)
	{
		const auto mesh = m_gpuMeshCache->Request(create.Static.Mesh);
		m_primitives.push_back(
			{.Object = create.Object, .Static = create.Static, .GpuMesh = mesh, .GpuSceneSlot = m_gpuSceneSlots->Allocate(), .bGpuMeshResident = m_gpuMeshCache->Resolve(mesh) != nullptr});
	}
}

static std::string_view SkyTexturePath(const std::optional<SceneSkyDesc>& sky) noexcept
{
	return sky ? std::string_view(sky->skyTexture.texturePath) : std::string_view{};
}

void RenderScene::PublishResources(const RenderSceneDelta& delta)
{
	if (delta.Materials)
	{
		m_materials = *delta.Materials;
	}
	const bool bSkyTextureChanged = delta.Sky.bPublished && SkyTexturePath(m_sky) != SkyTexturePath(delta.Sky.Value);
	if (delta.Sky.bPublished)
	{
		m_sky = delta.Sky.Value;
	}

	const bool bSceneTexturesChanged = delta.Materials.has_value() || bSkyTextureChanged;
	if (bSceneTexturesChanged && m_materials.Generation != 0)
	{
		std::vector<std::string_view> textureReferences;
		for (const MaterialDesc& material : m_materials.Values)
		{
			for (const auto& texture : material.textureReferences)
			{
				textureReferences.push_back(texture.texturePath);
			}
		}

		const std::string_view skyTexture = SkyTexturePath(m_sky);
		if (!skyTexture.empty())
		{
			textureReferences.push_back(skyTexture);
		}
		m_textureCache->SynchronizeSceneTextures(textureReferences, m_materials.Generation);
	}
	if (delta.bResetScene)
	{
		m_instanceGroups = delta.InstanceGroups;
	}
}

void RenderScene::RetainReferencedGpuMeshes() noexcept
{
	std::vector<GpuMeshHandle> handles;
	handles.reserve(m_primitives.size());
	for (const RenderPrimitive& primitive : m_primitives)
	{
		if (primitive.GpuMesh)
		{
			handles.push_back(primitive.GpuMesh);
		}
	}

	m_gpuMeshCache->RetainOnly(handles);
}

bool RenderScene::IsObjectAvailable(RenderObjectId primitiveId, const RenderSceneDelta& delta) const noexcept
{
	if (!delta.bResetScene)
	{
		return Find(primitiveId) != nullptr;
	}
	return std::ranges::binary_search(delta.Creates, primitiveId, {}, &RenderObjectCreate::Object);
}

const RenderPrimitive* RenderScene::Find(RenderObjectId primitiveId) const noexcept
{
	const auto primitive = std::lower_bound(
		m_primitives.begin(),
		m_primitives.end(),
		primitiveId,
		[](const RenderPrimitive& candidate, RenderObjectId identity) { return candidate.Object < identity; });

	return primitive == m_primitives.end() || primitive->Object != primitiveId ? nullptr : &*primitive;
}

RenderPrimitive* RenderScene::FindMutable(RenderObjectId primitiveId) noexcept
{
	return const_cast<RenderPrimitive*>(std::as_const(*this).Find(primitiveId));
}
