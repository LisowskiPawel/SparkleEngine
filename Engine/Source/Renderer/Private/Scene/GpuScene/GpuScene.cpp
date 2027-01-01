// The scene as GPU buffers, brought up to date for each frame.

#include "Scene/GpuScene/GpuScene.h"

#include "Scene/Frame/RenderGeometry.h"

GpuScene::GpuScene(RhiResourceAllocator& resources, const GpuMeshCache& meshes) noexcept :
	m_lights(resources),
	m_instances(resources),
	m_hitGeometry(resources, meshes)
{
}

GpuSceneBuffers GpuScene::Update(const RenderGeometry& geometry, const RenderLightRows& lights, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex)
{
	GpuSceneBuffers update = {
		.Lighting = m_lights.Update(lights, frameIndex),
		.Geometry = m_instances.Update(geometry, rasterInstanceSlots, frameIndex),
		.RayTracing = m_hitGeometry.Update(geometry.MeshInstances)};
	return update;
}
