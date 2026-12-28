// The scene as GPU buffers, brought up to date for each frame.

#pragma once

#include "Scene/GpuScene/GpuSceneEmissiveTriangleBuffers.h"
#include "Scene/GpuScene/GpuSceneInstanceBuffers.h"
#include "Scene/GpuScene/GpuSceneLightBuffers.h"
#include "Scene/GpuScene/GpuSceneRayTracingHitBuffers.h"

#include <cstdint>
#include <span>

class GpuScene final
{
public:
	GpuScene(RhiResourceService& resources, const GpuMeshCache& meshes) noexcept;

	GpuSceneBuffers Update(const RenderSceneFrame& frame, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex);

private:
	GpuSceneLightBuffers m_lights;
	GpuSceneInstanceBuffers m_instances;
	GpuSceneRayTracingHitBuffers m_hitGeometry;
	GpuSceneEmissiveTriangleBuffers m_emissiveTriangles;
};
