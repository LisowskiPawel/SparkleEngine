#pragma once

#include "Meshes/GpuMeshHandle.h"
#include "RayTracing/Acceleration/RayTracingBuildBuffers.h"

#include <DirectXMath.h>

#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <vector>

class GpuMesh;
class GpuMeshCache;
class PassExecutionDiagnostics;
class RenderCommandList;
class RenderHardwareInterface;
struct MeshDraw;
struct PreparedRenderScene;

class RayTracingBlasCache final
{
public:
	struct BlasHandle final
	{
		RhiResourceHandle resource = {};
		RhiGpuVirtualAddress gpuAddress = 0;
		bool bBuiltThisFrame = false;

		bool IsValid() const noexcept;
	};

	RayTracingBlasCache(RenderHardwareInterface& renderHardwareInterface, const GpuMeshCache& meshes) noexcept;
	~RayTracingBlasCache() noexcept;

	RayTracingBlasCache(const RayTracingBlasCache&) = delete;
	RayTracingBlasCache& operator=(const RayTracingBlasCache&) = delete;
	RayTracingBlasCache(RayTracingBlasCache&&) = delete;
	RayTracingBlasCache& operator=(RayTracingBlasCache&&) = delete;

	void BeginFrame() noexcept;
	BlasHandle EnsureBlas(
		RenderCommandList& commandList,
		const PreparedRenderScene& preparedScene,
		const MeshDraw& draw,
		std::uint32_t gpuSceneSlot,
		PassExecutionDiagnostics* diagnostics = nullptr) noexcept;
	void EndFrame() noexcept;
	void Clear() noexcept;

private:
	struct EntryKey final
	{
		GpuMeshHandle Mesh;
		std::optional<std::uint32_t> SkinnedSlot;

		auto operator<=>(const EntryKey&) const noexcept = default;
	};

	struct Entry final
	{
		RhiRayTracingGeometryDesc geometry = {};
		RhiOwnedResourceHandle dynamicVertexBuffer = {};
		RayTracingBuildBuffers buffers;
		bool bTouchedThisFrame = false;
	};

	void ReleaseEntryResources(Entry& entry) noexcept;
	BlasHandle BuildBlas(RenderCommandList& commandList, const RhiRayTracingGeometryDesc& geometry, Entry& entry, PassExecutionDiagnostics* diagnostics) noexcept;
	RhiRayTracingGeometryDesc BuildSkinnedGeometry(const PreparedRenderScene& preparedScene, const MeshDraw& draw, const GpuMesh& mesh, Entry& entry) noexcept;
	void ReplaceDynamicVertexBuffer(std::span<const DirectX::XMFLOAT3> positions, Entry& entry) noexcept;
	BlasHandle BuildHandle(const Entry& entry) const noexcept;

	RenderHardwareInterface& m_renderHardwareInterface;
	const GpuMeshCache& m_meshes;
	std::map<EntryKey, Entry> m_entries;
	std::vector<DirectX::XMFLOAT3> m_skinnedPositionScratch;
};
