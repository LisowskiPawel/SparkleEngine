#pragma once

#include "RayTracing/RayTracingExecutionFrontend.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <memory>

class RenderCommandList;
class RenderHardwareInterface;
class GpuMeshCache;
class PassExecutionDiagnostics;
class RayTracingBlasCache;
class RayTracingTlasBuilder;
struct PreparedRenderScene;

class RenderRayTracingScene final
{
public:
	RenderRayTracingScene(RenderHardwareInterface& renderHardwareInterface, const GpuMeshCache& meshes) noexcept;
	~RenderRayTracingScene() noexcept;

	RenderRayTracingScene(const RenderRayTracingScene&) = delete;
	RenderRayTracingScene& operator=(const RenderRayTracingScene&) = delete;
	RenderRayTracingScene(RenderRayTracingScene&&) = delete;
	RenderRayTracingScene& operator=(RenderRayTracingScene&&) = delete;

	RhiOwnedResourceHandle Prepare(const PreparedRenderScene& preparedScene) noexcept;
	void Build(RenderCommandList& commandList, const PreparedRenderScene& preparedScene, PassExecutionDiagnostics* diagnostics = nullptr) noexcept;
	void Clear() noexcept;

	RayTracingExecutionFrontend GetExecutionFrontend() const noexcept { return m_executionFrontend; }

private:
	RayTracingExecutionFrontend m_executionFrontend = RayTracingExecutionFrontend::None;
	std::unique_ptr<RayTracingBlasCache> m_blasCache;
	std::unique_ptr<RayTracingTlasBuilder> m_tlasBuilder;
};
