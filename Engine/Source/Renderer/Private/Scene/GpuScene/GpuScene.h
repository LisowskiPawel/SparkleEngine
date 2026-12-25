#pragma once

#include <cstdint>
#include <memory>
#include <span>

class GpuMeshCache;
class RhiResourceService;
struct PreparedRenderScene;
struct GpuSceneBuffers;

class GpuScene final
{
public:
	GpuScene(RhiResourceService& resourceService, const GpuMeshCache& meshes);
	~GpuScene() noexcept;

	GpuScene(const GpuScene&) = delete;
	GpuScene& operator=(const GpuScene&) = delete;

	const GpuSceneBuffers& Update(const PreparedRenderScene& preparedScene, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex);
	void Reset() noexcept;

private:
	struct Impl;
	std::unique_ptr<Impl> m_impl;
};
