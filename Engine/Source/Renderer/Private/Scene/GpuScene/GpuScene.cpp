#include "Scene/GpuScene/GpuScene.h"

#include "RHI/Public/Device/RhiFrameConstants.h"
#include "Scene/GpuScene/GpuSceneInstanceBuffers.h"
#include "Scene/GpuScene/GpuSceneLightBuffers.h"
#include "Scene/GpuScene/GpuSceneRayTracingHitBuffers.h"
#include "Scene/Materials/GpuMaterialTable.h"
#include "Scene/Preparation/PreparedRenderScene.h"

#include <array>

struct GpuScene::Impl final
{
	Impl(RhiResourceService& resourceService, const GpuMeshCache& meshes) noexcept :
		Lighting(resourceService),
		GeometryBuffers(resourceService),
		RayTracing(resourceService, meshes)
	{
	}

	const GpuSceneBuffers& Update(const PreparedRenderScene& preparedScene, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex)
	{
		GpuSceneBuffers& bindings = Frames[frameIndex % Frames.size()];
		bindings.Lighting = Lighting.Update(preparedScene, frameIndex);
		bindings.Geometry = GeometryBuffers.Update(preparedScene, rasterInstanceSlots, frameIndex);
		bindings.Materials = preparedScene.materialTable->GetMaterialBufferBinding();
		bindings.RayTracing = RayTracing.Update(preparedScene);
		return bindings;
	}

	void Reset() noexcept
	{
		Lighting.Reset();
		GeometryBuffers.Reset();
		RayTracing.Reset();
		Frames = {};
	}

	GpuSceneLightBuffers Lighting;
	GpuSceneInstanceBuffers GeometryBuffers;
	GpuSceneRayTracingHitBuffers RayTracing;
	// Slot reuse waits for its submission token, preserving borrowed bindings through execution.
	std::array<GpuSceneBuffers, RhiFrameConstants::MaxFrameSlotCount> Frames;
};

GpuScene::GpuScene(RhiResourceService& resourceService, const GpuMeshCache& meshes) :
	m_impl(std::make_unique<Impl>(resourceService, meshes))
{
}

GpuScene::~GpuScene() noexcept = default;

const GpuSceneBuffers& GpuScene::Update(const PreparedRenderScene& preparedScene, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex)
{
	return m_impl->Update(preparedScene, rasterInstanceSlots, frameIndex);
}

void GpuScene::Reset() noexcept
{
	m_impl->Reset();
}
