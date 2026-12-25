#include "Scene/GpuScene/RenderGpuScene.h"

#include "RHI/Public/Frame/RhiFrameConstants.h"
#include "Scene/GpuScene/RenderGpuGeometryBuffers.h"
#include "Scene/GpuScene/RenderGpuLighting.h"
#include "Scene/GpuScene/RenderGpuRayTracing.h"
#include "Scene/Materials/RenderMaterialGeneration.h"
#include "Scene/Preparation/PreparedRenderScene.h"

#include <array>

struct RenderGpuScene::Impl final
{
	Impl(RhiResourceService& resourceService, const GpuMeshCache& meshes) noexcept :
		Lighting(resourceService),
		GeometryBuffers(resourceService),
		RayTracing(resourceService, meshes)
	{
	}

	const RenderSceneGpuBindings& Update(const PreparedRenderScene& preparedScene, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex)
	{
		RenderSceneGpuBindings& bindings = Frames[frameIndex % Frames.size()];
		bindings.Lighting = Lighting.Update(preparedScene, frameIndex);
		bindings.Geometry = GeometryBuffers.Update(preparedScene, rasterInstanceSlots, frameIndex);
		bindings.Materials = preparedScene.materialGeneration->GetMaterialBufferBinding();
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

	RenderGpuLighting Lighting;
	RenderGpuGeometryBuffers GeometryBuffers;
	RenderGpuRayTracing RayTracing;
	// Slot reuse waits for its submission token, preserving borrowed bindings through execution.
	std::array<RenderSceneGpuBindings, RhiFrameConstants::MaxFrameSlotCount> Frames;
};

RenderGpuScene::RenderGpuScene(RhiResourceService& resourceService, const GpuMeshCache& meshes) :
	m_impl(std::make_unique<Impl>(resourceService, meshes))
{
}

RenderGpuScene::~RenderGpuScene() noexcept = default;

const RenderSceneGpuBindings& RenderGpuScene::Update(const PreparedRenderScene& preparedScene, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex)
{
	return m_impl->Update(preparedScene, rasterInstanceSlots, frameIndex);
}

void RenderGpuScene::Reset() noexcept
{
	m_impl->Reset();
}
