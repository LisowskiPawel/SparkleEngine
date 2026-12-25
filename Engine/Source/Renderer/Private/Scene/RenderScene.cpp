#include "Scene/RenderScene.h"

#include "Meshes/GpuMeshCache.h"
#include "Textures/TextureCache.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "Scene/GpuScene/GpuScene.h"
#include "Scene/Materials/MaterialCache.h"
#include "Scene/RayTracing/RayTracingScene.h"

#include <utility>

RenderScene::RenderScene(GpuMeshCache& gpuMeshCache, TextureCache& textureCache, DynamicRhi& rhi) :
	m_renderGpuScene(std::make_unique<GpuScene>(rhi.GetResourceService(), gpuMeshCache)),
	m_renderRayTracingScene(std::make_unique<RayTracingScene>(rhi, gpuMeshCache)),
	m_gpuMeshCache(&gpuMeshCache),
	m_textureCache(&textureCache),
	m_materialCache(std::make_unique<MaterialCache>(textureCache, rhi))
{
}

RenderScene::~RenderScene() noexcept = default;

const GpuSceneBuffers& RenderScene::UpdateGpuScene(const PreparedRenderScene& preparedScene, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex)
{
	return m_renderGpuScene->Update(preparedScene, rasterInstanceSlots, frameIndex);
}

bool RenderScene::Apply(RenderSceneUpdate&& scene)
{
	if (!ValidateDelta(scene.Structural) || !ValidateDynamic(scene.Dynamic, scene.Structural))
	{
		return false;
	}
	ApplyValidatedDelta(scene.Structural);
	ApplyDynamic(std::move(scene.Dynamic));
	return true;
}

void RenderScene::BuildMaterials(PreparedRenderScene& preparedScene)
{
	m_materialCache->BuildMaterials(m_materials, m_materialRevision, preparedScene);
}
