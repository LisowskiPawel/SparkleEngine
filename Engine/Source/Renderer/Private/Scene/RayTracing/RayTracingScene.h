#pragma once

#include "Passes/RayTracing/RayTracingTraceMode.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <memory>

class RhiCommandList;
class DynamicRhi;
class GpuMeshCache;
class PassExecutionDiagnostics;
class RayTracingBlasCache;
class RayTracingTlasBuilder;
struct PreparedRenderScene;

class RayTracingScene final
{
public:
	RayTracingScene(DynamicRhi& rhi, const GpuMeshCache& meshes) noexcept;
	~RayTracingScene() noexcept;

	RayTracingScene(const RayTracingScene&) = delete;
	RayTracingScene& operator=(const RayTracingScene&) = delete;
	RayTracingScene(RayTracingScene&&) = delete;
	RayTracingScene& operator=(RayTracingScene&&) = delete;

	RhiOwnedResourceHandle Prepare(const PreparedRenderScene& preparedScene) noexcept;
	void Build(RhiCommandList& commandList, const PreparedRenderScene& preparedScene, PassExecutionDiagnostics* diagnostics = nullptr) noexcept;
	void Clear() noexcept;

	RayTracingTraceMode GetExecutionFrontend() const noexcept { return m_executionFrontend; }

private:
	RayTracingTraceMode m_executionFrontend = RayTracingTraceMode::None;
	std::unique_ptr<RayTracingBlasCache> m_blasCache;
	std::unique_ptr<RayTracingTlasBuilder> m_tlasBuilder;
};
