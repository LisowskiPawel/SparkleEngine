// The render thread's scene: the level as the game thread last submitted it, and the GPU scenes drawn and traced from it.

#include "Scene/RenderScene.h"

#include "Meshes/GpuMeshCache.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "Scene/Frame/RenderGeometry.h"
#include "Textures/TextureCache.h"

#include <algorithm>
#include <array>
#include <functional>
#include <iterator>
#include <string_view>
#include <utility>

RenderScene::RenderScene(GpuMeshCache& gpuMeshCache, TextureCache& textureCache, DynamicRhi& dynamicRhi) :
	m_gpuMeshCache(gpuMeshCache),
	m_textureCache(textureCache),
	m_dynamicRhi(dynamicRhi),
	m_gpuScene(dynamicRhi.GetResourceAllocator(), gpuMeshCache),
	m_rayTracingScene(dynamicRhi, gpuMeshCache)
{
}

bool RenderScene::Apply(RenderSceneUpdate&& update)
{
	const bool bInvalidUpdate = !ValidateDelta(update.Structural) || !ValidateDynamic(update.Dynamic, update.Structural);
	if (bInvalidUpdate)
	{
		return false;
	}

	ApplyStructure(update.Structural);
	DrawSkyOnceResident();
	ApplyDynamic(std::move(update.Dynamic));

	return true;
}

void RenderScene::ApplyStructure(RenderSceneDelta& delta)
{
	if (delta.bResetScene)
	{
		ResetScene();
		CreatePrimitives(delta.Creates);
		m_jointMatrixRanges = std::move(delta.JointMatrixRanges);
	}

	ApplyMaterialsAndSky(delta);
}

void RenderScene::ResetScene()
{
	m_textureCache.UnloadSceneTextures();
	m_rayTracingScene.Clear();
	m_primitives.clear();
	m_drawnSky.reset();
	m_renderedSkyRotation.reset();
	m_gpuMeshCache.RetireSceneMeshes();
	m_previousJointMatrices.clear();
	m_bJointMatricesRendered = false;
}

void RenderScene::CreatePrimitives(std::span<RenderObjectCreate> creates)
{
	const auto createCount = creates.size();
	m_primitives.reserve(createCount);
	for (RenderObjectCreate& create : creates)
	{
		const GpuMeshHandle mesh = m_gpuMeshCache.Request(create.Static.Mesh);
		m_primitives.push_back({.Object = create.Object, .Static = std::move(create.Static), .GpuMesh = mesh});
	}
}

void RenderScene::RequestPendingGpuMeshes() noexcept
{
	for (RenderPrimitive& primitive : m_primitives)
	{
		// The mesh cache refuses a request while its backlog is full.
		const bool bHasGpuMesh = static_cast<bool>(primitive.GpuMesh);
		if (!bHasGpuMesh)
		{
			primitive.GpuMesh = m_gpuMeshCache.Request(primitive.Static.Mesh);
		}
	}
}

static std::array<std::string_view, 3> GetSkyTexturePaths(const std::optional<SceneSkyDesc>& sky) noexcept
{
	const bool bHasSky = static_cast<bool>(sky);
	if (!bHasSky)
	{
		return {};
	}

	std::array<std::string_view, 3> skyTexturePaths = {sky->Image.TexturePath, sky->SecondImage.TexturePath, sky->NextTexturePath};
	return skyTexturePaths;
}

void RenderScene::ApplyMaterialsAndSky(RenderSceneDelta& delta)
{
	const bool bHasMaterials = static_cast<bool>(delta.Materials);
	if (bHasMaterials)
	{
		m_materials = std::move(*delta.Materials);
		m_materialTable.reset();
	}

	const bool bSkyTextureChanged = delta.bSkyChanged && GetSkyTexturePaths(m_sky) != GetSkyTexturePaths(delta.Sky);
	if (delta.bSkyChanged)
	{
		m_sky = std::move(delta.Sky);
	}

	const bool bRefreshMaterials = delta.Materials || bSkyTextureChanged;
	if (bRefreshMaterials)
	{
		SynchronizeTextures();
	}
}

void RenderScene::DrawSkyOnceResident()
{
	const bool bFirstResident = !m_sky || m_textureCache.IsTextureResident(m_sky->Image.TexturePath);
	const bool bSecondResident = !m_sky || m_textureCache.IsTextureResident(m_sky->SecondImage.TexturePath);
	const bool bPendingTextures = !bFirstResident || !bSecondResident;
	if (bPendingTextures)
	{
		return;
	}

	const bool bTextureChanged = GetSkyTexturePaths(m_drawnSky) != GetSkyTexturePaths(m_sky);
	m_drawnSky = m_sky;
	if (bTextureChanged)
	{
		// Releases the textures of the sky that was drawn until now.
		SynchronizeTextures();
	}
}

void RenderScene::SynchronizeTextures()
{
	const bool bMissingGeneration = m_materials.Generation == 0;
	if (bMissingGeneration)
	{
		return;
	}

	std::vector<std::string_view> references;
	for (const MaterialDesc& material : m_materials.Values)
	{
		for (const MaterialTextureReference& texture : material.TextureReferences)
		{
			references.push_back(texture.TexturePath);
		}
	}

	for (const std::optional<SceneSkyDesc>& sky : {std::cref(m_sky), std::cref(m_drawnSky)})
	{
		const auto& skyTexturePaths = GetSkyTexturePaths(sky);
		std::ranges::copy_if(
			skyTexturePaths,
			std::back_inserter(references),
			[](std::string_view path)
			{
				const bool bMatches = !path.empty();
				return bMatches;
			});
	}

	m_textureCache.SynchronizeSceneTextures(references);
}

void RenderScene::ApplyDynamic(RenderSceneDynamicData&& dynamic) noexcept
{
	for (const RenderObjectDynamicData& object : dynamic.Objects)
	{
		m_primitives[object.Object.GetValue()].Dynamic = object;
	}

	m_lights = std::move(dynamic.Lights);

	// A submission that was never rendered does not replace the pose motion vectors are measured from.
	if (m_bJointMatricesRendered)
	{
		m_previousJointMatrices = std::move(m_jointMatrices);
		m_bJointMatricesRendered = false;
	}

	m_jointMatrices = std::move(dynamic.JointMatrices);
}

const std::shared_ptr<const GpuMaterialTable>& RenderScene::UpdateMaterialTable()
{
	const bool bMissingMaterials = m_materialTable == nullptr || m_materialTable->GetTextureBindingRevision() != m_textureCache.GetBindingRevision();
	if (bMissingMaterials)
	{
		m_materialTable = std::make_shared<const GpuMaterialTable>(m_materials, m_textureCache, m_dynamicRhi);
	}

	return m_materialTable;
}

void RenderScene::RecordRenderedTransforms(std::span<const MeshInstance> instances, float skyRotation)
{
	for (RenderPrimitive& primitive : m_primitives)
	{
		primitive.RenderedObjectToWorldMatrix.reset();
	}

	for (const MeshInstance& instance : instances)
	{
		m_primitives[instance.Object.GetValue()].RenderedObjectToWorldMatrix = instance.ObjectToWorldMatrix;
	}

	m_bJointMatricesRendered = true;
	m_renderedSkyRotation = skyRotation;
}

std::span<const DirectX::XMFLOAT4X4> RenderScene::FindPreviousJointMatrices(const RenderJointMatrixRange& range) const noexcept
{
	const bool bHasRenderedTransform = static_cast<bool>(m_primitives[range.Object.GetValue()].RenderedObjectToWorldMatrix);
	if (!bHasRenderedTransform)
	{
		return {};
	}

	// Joint ranges stay fixed for a scene generation, so one range addresses both poses.
	auto previousJointMatrices = std::span(m_previousJointMatrices).subspan(range.JointMatrixOffset, range.JointMatrixCount);
	return previousJointMatrices;
}
