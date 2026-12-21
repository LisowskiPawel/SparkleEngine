#include "Scene/RenderScene.h"

#include "Meshes/GpuMeshCache.h"
#include "Textures/TextureCache.h"
#include "Scene/GpuScene/RenderGpuScene.h"
#include "Scene/RayTracing/RenderRayTracingScene.h"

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
}

void RenderScene::ApplyValidatedDelta(RenderSceneDelta& delta)
{
	if (delta.bResetScene)
	{
		ResetSceneStorage();
		ApplyCreates(delta.Creates);
		m_jointMatrixRanges = std::move(delta.JointMatrixRanges);
	}
	UpdateSceneRevisions(delta);
	for (const auto& update : delta.MaterialUpdates)
	{
		FindMutable(update.Object)->Static.Material = update.Material;
	}
	PublishResources(delta);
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
	// In-flight frames keep the retired GPU resources that contain their scene-local indices.
	m_renderGpuScene->Reset();
	m_renderRayTracingScene->Clear();
	m_primitives.clear();
	m_gpuMeshCache->RetireSceneMeshes();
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
		m_primitives[dynamicPrimitive.Object.GetValue()].Dynamic = dynamicPrimitive;
	}
	m_lights = std::move(dynamic.Lights);
	// An update that never reached preparation cannot replace the last prepared pose.
	if (m_bCurrentPalettesPrepared)
	{
		m_previousJointMatrices = std::move(m_jointMatrices);
		m_bCurrentPalettesPrepared = false;
	}
	m_jointMatrices = std::move(dynamic.JointMatrices);
}

void RenderScene::ApplyCreates(std::span<RenderObjectCreate> creates)
{
	m_primitives.reserve(creates.size());
	for (auto& create : creates)
	{
		const auto mesh = m_gpuMeshCache->Request(create.Static.Mesh);
		m_primitives.push_back({.Object = create.Object, .Static = std::move(create.Static), .GpuMesh = mesh, .bGpuMeshResident = m_gpuMeshCache->Resolve(mesh) != nullptr});
	}
}

static std::string_view SkyTexturePath(const std::optional<SceneSkyDesc>& sky) noexcept
{
	return sky ? std::string_view(sky->texturePath) : std::string_view{};
}

void RenderScene::PublishResources(RenderSceneDelta& delta)
{
	if (delta.Materials)
	{
		m_materials = std::move(*delta.Materials);
	}
	const bool bSkyTextureChanged = delta.Sky.bPublished && SkyTexturePath(m_sky) != SkyTexturePath(delta.Sky.Value);
	if (delta.Sky.bPublished)
	{
		m_sky = std::move(delta.Sky.Value);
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
		m_instanceGroups = std::move(delta.InstanceGroups);
	}
}

bool RenderScene::IsObjectAvailable(RenderObjectId primitiveId, const RenderSceneDelta& delta) const noexcept
{
	if (!delta.bResetScene)
	{
		return Find(primitiveId) != nullptr;
	}
	const std::size_t index = primitiveId.GetValue();
	return index < delta.Creates.size() && delta.Creates[index].Object == primitiveId;
}

const RenderPrimitive* RenderScene::Find(RenderObjectId primitiveId) const noexcept
{
	const std::size_t index = primitiveId.GetValue();
	if (index >= m_primitives.size() || m_primitives[index].Object != primitiveId)
	{
		return nullptr;
	}
	return &m_primitives[index];
}

RenderPrimitive* RenderScene::FindMutable(RenderObjectId primitiveId) noexcept
{
	return const_cast<RenderPrimitive*>(std::as_const(*this).Find(primitiveId));
}
