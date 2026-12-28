// The acceleration structures rays are traced against: one top level over the frame's mesh instances and their bottom levels.

#pragma once

#include "Scene/RayTracing/RayTracingBlasCache.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

struct RenderGeometry;

// How the scene traces rays on this device: not at all, with inline ray queries, or through a ray-tracing pipeline.
enum class RayTracingTraceMode : std::uint8_t
{
	None,
	Inline,
	Pipeline,
};

// Which hit shaders a traced mesh instance runs. Instance contributions select these records in the material pipeline's shader table.
enum class RayTracingMaterialHitGroup : std::uint8_t
{
	Opaque,
	AlphaTested,
};

class RayTracingScene final
{
public:
	RayTracingScene(DynamicRhi& dynamicRhi, const GpuMeshCache& meshes) noexcept;
	~RayTracingScene() noexcept;

	RayTracingScene(const RayTracingScene&) = delete;
	RayTracingScene& operator=(const RayTracingScene&) = delete;

	// Makes room for the frame's instances and returns the top level, so the frame graph can track it before it is built.
	RhiOwnedResourceHandle Prepare(std::size_t instanceCount) noexcept;
	void Build(RhiCommandList& commandList, const RenderGeometry& geometry, PassExecutionDiagnostics& diagnostics) noexcept;
	void Clear() noexcept;

	RayTracingTraceMode GetTraceMode() const noexcept { return m_traceMode; }

private:
	void ReserveTlas(std::uint32_t instanceCount) noexcept;
	std::vector<RhiRayTracingInstanceDesc> CollectInstances(RhiCommandList& commandList, const RenderGeometry& geometry, PassExecutionDiagnostics& diagnostics) noexcept;
	void UploadInstances(std::span<const RhiRayTracingInstanceDesc> instances) noexcept;

	DynamicRhi& m_dynamicRhi;
	RayTracingTraceMode m_traceMode = RayTracingTraceMode::None;
	RayTracingBlasCache m_blasCache;
	RayTracingBuildBuffers m_tlasBuffers;
	RhiOwnedResourceHandle m_tlasInstanceBuffer = {};

	// A refit is valid only for a top level that was built to allow it and still holds the same number of instances.
	bool m_bTlasAllowsUpdate = false;
	bool m_bTlasCanRefit = false;
	std::optional<std::uint32_t> m_builtInstanceCount;
};
