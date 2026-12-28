// The bottom-level acceleration structures of the scene: one per static mesh, one per skinned mesh instance.

#pragma once

#include "Meshes/GpuMeshHandle.h"
#include "Scene/RayTracing/RayTracingBuildBuffers.h"

#include <DirectXMath.h>

#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <vector>

class GpuMesh;
class GpuMeshCache;
class PassExecutionDiagnostics;
class RhiCommandList;
struct MeshInstance;

struct RayTracingBlas final
{
	RhiResourceHandle Resource = {};
	RhiGpuVirtualAddress GpuAddress = 0;

	// A structure built by this frame's commands needs a barrier before the top level reads it.
	bool bBuiltThisFrame = false;
};

class RayTracingBlasCache final
{
public:
	RayTracingBlasCache(DynamicRhi& dynamicRhi, const GpuMeshCache& meshes) noexcept;
	~RayTracingBlasCache() noexcept;

	RayTracingBlasCache(const RayTracingBlasCache&) = delete;
	RayTracingBlasCache& operator=(const RayTracingBlasCache&) = delete;

	// Between BeginFrame and EndFrame every structure the frame still needs is requested; the rest are released.
	void BeginFrame() noexcept;
	RayTracingBlas EnsureBlas(RhiCommandList& commandList, const MeshInstance& instance, std::span<const DirectX::XMFLOAT4X4> jointMatrices, PassExecutionDiagnostics& diagnostics) noexcept;
	void EndFrame() noexcept;
	void Clear() noexcept;

private:
	// A skinned instance deforms on its own, so it cannot share the structure of its mesh.
	struct EntryKey final
	{
		GpuMeshHandle Mesh;
		std::optional<std::uint32_t> SkinnedSlot;

		auto operator<=>(const EntryKey&) const noexcept = default;
	};

	struct Entry final
	{
		RhiOwnedResourceHandle SkinnedVertexBuffer = {};
		RayTracingBuildBuffers Buffers;
		bool bUsedThisFrame = false;
	};

	void Release(Entry& entry) noexcept;
	void BuildBlas(RhiCommandList& commandList, const RhiRayTracingGeometryDesc& geometry, Entry& entry, PassExecutionDiagnostics& diagnostics) noexcept;
	RhiRayTracingGeometryDesc BuildSkinnedGeometry(const GpuMesh& mesh, const MeshInstance& instance, std::span<const DirectX::XMFLOAT4X4> jointMatrices, Entry& entry) noexcept;
	void ReplaceSkinnedVertexBuffer(std::span<const DirectX::XMFLOAT3> positions, Entry& entry) noexcept;

	DynamicRhi& m_dynamicRhi;
	const GpuMeshCache& m_meshes;
	std::map<EntryKey, Entry> m_entries;

	// Reused for every skinned instance so posing does not allocate each frame.
	std::vector<DirectX::XMFLOAT3> m_skinnedPositions;
};
