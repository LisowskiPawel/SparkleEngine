#pragma once

#include "Scene/GpuScene/PersistentStructuredBuffer.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <cstdint>
#include <span>
#include <vector>

struct PreparedRenderPrimitive;
struct PreparedRenderScene;

class RenderGpuGeometryState final
{
public:
	void Update(const PreparedRenderScene& preparedScene);
	void CollectMeshInstanceWriteRanges(std::uint64_t appliedRevision, std::vector<StructuredBufferElementRange>& ranges) const;
	void Reset() noexcept;

	std::span<const MeshInstanceData> GetMeshInstances() const noexcept { return m_meshInstances; }

	std::uint64_t GetMeshInstanceRevision() const noexcept { return m_meshInstanceRevision; }


private:
	static MeshInstanceData BuildMeshInstance(const PreparedRenderPrimitive& primitive) noexcept;
	static bool HasSameMeshInstance(const MeshInstanceData& left, const MeshInstanceData& right) noexcept;

	std::vector<MeshInstanceData> m_meshInstances;
	std::vector<std::uint64_t> m_meshInstanceElementRevisions;
	std::uint64_t m_meshInstanceRevision = 0u;
};
