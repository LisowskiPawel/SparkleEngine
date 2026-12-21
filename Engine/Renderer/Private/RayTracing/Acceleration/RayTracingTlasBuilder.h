#pragma once

#include "RHI/Public/RayTracing/RhiRayTracingDesc.h"
#include "RayTracing/Acceleration/RayTracingBuildBuffers.h"

#include <cstdint>
#include <optional>

class RenderCommandList;
class RenderHardwareInterface;
class PassExecutionDiagnostics;
class RayTracingShaderTablePlan;
class RayTracingBlasCache;
struct MeshDraw;
struct PreparedRenderScene;

class RayTracingTlasBuilder final
{
public:
	explicit RayTracingTlasBuilder(RenderHardwareInterface& renderHardwareInterface) noexcept;
	~RayTracingTlasBuilder() noexcept;

	RayTracingTlasBuilder(const RayTracingTlasBuilder&) = delete;
	RayTracingTlasBuilder& operator=(const RayTracingTlasBuilder&) = delete;
	RayTracingTlasBuilder(RayTracingTlasBuilder&&) = delete;
	RayTracingTlasBuilder& operator=(RayTracingTlasBuilder&&) = delete;

	void Prepare(std::uint32_t instanceCapacity) noexcept;
	void Build(
		RenderCommandList& commandList,
		const PreparedRenderScene& preparedScene,
		RayTracingBlasCache& blasCache,
		const RayTracingShaderTablePlan& shaderTablePlan,
		PassExecutionDiagnostics* diagnostics = nullptr) noexcept;

	RhiOwnedResourceHandle GetResource() const noexcept { return m_buffers.Structure; }

	void Clear() noexcept;

private:
	struct BuildState;

	static ERhiTlasBuildFlags ResolveTlasBuildFlags(RenderHardwareInterface& renderHardwareInterface) noexcept;
	static std::uint64_t ResolveScratchSize(const RhiRayTracingAccelerationStructurePrebuildInfo& prebuildInfo, ERhiTlasBuildFlags buildFlags) noexcept;
	static RhiRayTracingInstanceFlags ResolveInstanceFlags(const PreparedRenderScene& preparedScene, const MeshDraw& draw) noexcept;
	static void CollectInstances(
		RenderCommandList& commandList,
		const PreparedRenderScene& preparedScene,
		RayTracingBlasCache& blasCache,
		const RayTracingShaderTablePlan& shaderTablePlan,
		PassExecutionDiagnostics* diagnostics,
		BuildState& state) noexcept;
	void PrepareBuild(BuildState& state) noexcept;
	void RecordBuild(RenderCommandList& commandList, const BuildState& state, PassExecutionDiagnostics* diagnostics) const noexcept;
	RhiRayTracingAccelerationStructurePrebuildInfo EnsureResources(std::uint32_t instanceCount, ERhiTlasBuildFlags buildFlags) noexcept;

	RenderHardwareInterface& m_renderHardwareInterface;
	RhiOwnedResourceHandle m_instanceBuffer = {};
	RayTracingBuildBuffers m_buffers;
	bool m_bResourcesAllowUpdate = false;
	std::optional<std::uint32_t> m_builtInstanceCount;
};
