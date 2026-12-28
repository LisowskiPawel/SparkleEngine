// A mesh as the GPU holds it, described for every way the renderer draws or traces it.

#pragma once

#include "GameFramework/Public/Rendering/ImmutableRenderMeshHandle.h"
#include "Meshes/GpuMeshBuffer.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <DirectXMath.h>

#include <cstdint>
#include <span>

class RhiCommandList;
class DynamicRhi;
struct GpuMeshPreparedData;

struct GpuMeshBounds final
{
	DirectX::XMFLOAT3 Min = {};
	DirectX::XMFLOAT3 Max = {};
};

class GpuMesh final
{
public:
	static constexpr RhiPrimitiveTopology PrimitiveTopology = RhiPrimitiveTopology::TriangleList;
	static constexpr RhiFrontFaceWinding FrontFaceWinding = RhiFrontFaceWinding::Clockwise;

	// A static mesh has no skin influences of its own and binds the shared buffer given here.
	GpuMesh(DynamicRhi& dynamicRhi, RhiCommandList& commandList, ImmutableRenderMeshHandle source, const GpuMeshPreparedData& preparedData, RhiGpuDescriptorHandle staticSkinInfluences);

	GpuMesh(const GpuMesh&) = delete;
	GpuMesh& operator=(const GpuMesh&) = delete;
	GpuMesh(GpuMesh&&) = delete;
	GpuMesh& operator=(GpuMesh&&) = delete;

	void Bind(RhiCommandList& commandList) const noexcept;

	std::uint32_t GetIndexCount() const noexcept
	{
		const std::uint32_t indexCount = static_cast<std::uint32_t>(GetRayTracingHitIndices().size());
		return indexCount;
	}

	const RhiVertexInputDeclaration& GetVertexInputDeclaration() const noexcept;

	RhiGpuDescriptorHandle GetSkinInfluencesShaderResourceView() const noexcept { return m_skinInfluencesView; }

	RhiRayTracingGeometryDesc GetRayTracingGeometry() const noexcept;

	const GpuMeshBounds& GetLocalBounds() const noexcept { return m_localBounds; }

	std::span<const VertexData> GetVertices() const noexcept;

	std::span<const std::uint32_t> GetRayTracingHitIndices() const noexcept;

	bool HasSkinInfluences() const noexcept
	{
		const bool bSkinInfluences = !GetSkinInfluences().empty();
		return bSkinInfluences;
	}

	std::span<const VertexSkinInfluence> GetSkinInfluences() const noexcept;

private:
	void CreateVertexBuffer(RhiCommandList& commandList, const MeshData& meshData);
	void CreateIndexBuffer(RhiCommandList& commandList, const MeshData& meshData);

	DynamicRhi& m_dynamicRhi;
	ImmutableRenderMeshHandle m_source;
	GpuMeshBuffer m_vertexBuffer;
	GpuMeshBuffer m_indexBuffer;
	GpuMeshBuffer m_skinInfluences;
	RhiGpuDescriptorHandle m_skinInfluencesView = {};
	RhiVertexBufferView m_vertexBufferView{};
	RhiIndexBufferView m_indexBufferView{};
	GpuMeshBounds m_localBounds = {};
};
