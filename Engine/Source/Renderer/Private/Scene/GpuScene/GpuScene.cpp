// The scene as GPU buffers, brought up to date for each frame.

#include "Scene/GpuScene/GpuScene.h"

#include "Scene/Frame/RenderSceneFrame.h"

GpuScene::GpuScene(RhiResourceService& resources, const GpuMeshCache& meshes) noexcept :
	m_lights(resources),
	m_instances(resources),
	m_hitGeometry(resources, meshes)
{
}

GpuSceneBuffers GpuScene::Update(const RenderSceneFrame& frame, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex)
{
	GpuSceneBuffers update = {
		.Lighting = m_lights.Update(frame, frameIndex),
		.Geometry = m_instances.Update(frame, rasterInstanceSlots, frameIndex),
		.Materials = frame.MaterialTable->GetMaterialBufferView(),
		.RayTracing = m_hitGeometry.Update(frame)};
	return update;
}
