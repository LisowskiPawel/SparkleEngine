#pragma once

#include <cstdint>
#include <memory>
#include <span>

class GpuMeshCache;
class RhiResourceService;
struct PreparedRenderScene;
struct RenderSceneGpuBindings;

class RenderGpuScene final
{
public:
	RenderGpuScene(RhiResourceService& resourceService, const GpuMeshCache& meshes);
	~RenderGpuScene() noexcept;

	RenderGpuScene(const RenderGpuScene&) = delete;
	RenderGpuScene& operator=(const RenderGpuScene&) = delete;

	const RenderSceneGpuBindings& Update(const PreparedRenderScene& preparedScene, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex);
	void Reset() noexcept;

private:
	struct Impl;
	std::unique_ptr<Impl> m_impl;
};
