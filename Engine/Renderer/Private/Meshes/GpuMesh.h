#pragma once

#include "GameFramework/Public/Rendering/RenderAssetHandles.h"
#include "Meshes/GpuMeshBuffer.h"
#include "Meshes/GpuMeshHandle.h"
#include "RayTracing/RayTracingHitData.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "Assets/Public/Scene/Meshes/MeshSkinningData.h"

#include <DirectXMath.h>

#include <cstdint>
#include <span>
#include <vector>

class RenderCommandList;
class RenderHardwareInterface;
struct GpuMeshPreparedData;
struct MeshData;

struct GpuMeshBounds final
{
	DirectX::XMFLOAT3 Min = {};
	DirectX::XMFLOAT3 Max = {};
	bool bValid = false;
};

class GpuMesh final
{
public:
	GpuMesh(GpuMeshHandle handle, RenderHardwareInterface& rhi, RenderCommandList& commandList, GpuMeshPreparedData preparedData);
	~GpuMesh() noexcept;

	GpuMesh(const GpuMesh&) = delete;
	GpuMesh& operator=(const GpuMesh&) = delete;
	GpuMesh(GpuMesh&&) = delete;
	GpuMesh& operator=(GpuMesh&&) = delete;

	void Bind(RenderCommandList& commandList) const noexcept;

	std::uint32_t GetIndexCount() const noexcept { return m_indexCount; }

	std::uint32_t GetVertexCount() const noexcept { return m_vertexCount; }

	bool IsValid() const noexcept { return m_vertexBuffer.GetResource() && m_indexBuffer.GetResource(); }

	GpuMeshHandle GetHandle() const noexcept { return m_handle; }

	RhiIndexBufferView GetIndexBufferView() const noexcept;
	const RhiVertexInputDeclaration& GetVertexInputDeclaration() const noexcept;

	RhiPrimitiveTopology GetPrimitiveTopology() const noexcept { return RhiPrimitiveTopology::TriangleList; }

	ERhiFrontFaceWinding GetFrontFaceWinding() const noexcept { return ERhiFrontFaceWinding::Clockwise; }

	bool UsesDepthClipping() const noexcept { return true; }

	RhiOwnedResourceHandle GetVertexBufferResource() const noexcept { return m_vertexBuffer.GetResource(); }

	RhiOwnedResourceHandle GetIndexBufferResource() const noexcept { return m_indexBuffer.GetResource(); }

	RhiGpuDescriptorHandle GetSkinInfluencesShaderResourceView() const noexcept { return m_skinInfluences.GetShaderResourceView(); }

	RhiRayTracingGeometryDesc GetRayTracingGeometry() const noexcept;

	const GpuMeshBounds& GetLocalBounds() const noexcept { return m_localBounds; }

	bool HasRayTracingHitData() const noexcept { return !m_rayTracingHitVertices.empty(); }

	std::span<const RayTracingHitVertex> GetRayTracingHitVertices() const noexcept { return m_rayTracingHitVertices; }

	std::span<const std::uint32_t> GetRayTracingHitIndices() const noexcept;

	bool HasSkinInfluences() const noexcept { return !GetSkinInfluences().empty(); }

	std::span<const VertexSkinInfluence> GetSkinInfluences() const noexcept;

private:
	void CreateVertexBuffer(RenderCommandList& commandList, const MeshData& meshData);
	void CreateIndexBuffer(RenderCommandList& commandList, const MeshData& meshData);
	void CreateSkinInfluenceBuffer(RenderCommandList& commandList, GpuMeshPreparedData& preparedData);

	RenderHardwareInterface& m_rhi;
	ImmutableRenderMeshHandle m_source;
	GpuMeshHandle m_handle = {};
	GpuMeshBuffer m_vertexBuffer;
	GpuMeshBuffer m_indexBuffer;
	GpuMeshBuffer m_skinInfluences;
	RhiVertexBufferView m_vertexBufferView{};
	RhiIndexBufferView m_indexBufferView{};

	std::uint32_t m_vertexCount = 0;
	std::uint32_t m_indexCount = 0;
	GpuMeshBounds m_localBounds = {};
	std::vector<RayTracingHitVertex> m_rayTracingHitVertices;
};
