#include "PCH.h"
#include "Meshes/GpuMesh.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RHI/Public/Commands/RenderCommandList.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Meshes/GpuMeshPreparation.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "Assets/Public/Scene/Meshes/MeshData.h"

#include <cstddef>
#include <span>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gpuMeshLogger, "Renderer.GpuMesh");

GpuMesh::GpuMesh(GpuMeshHandle handle, RenderHardwareInterface& rhi, RenderCommandList& commandList, GpuMeshPreparedData preparedData) :
	m_rhi(rhi),
	m_source(std::move(preparedData.Source)),
	m_handle(handle),
	m_localBounds{.Min = preparedData.LocalBoundsMin, .Max = preparedData.LocalBoundsMax, .bValid = true}
{
	const MeshData& geometry = m_source.GetResource()->Geometry;
	m_vertexCount = geometry.GetVertexCount();
	m_indexCount = geometry.GetIndexCount();

	CreateVertexBuffer(commandList, geometry);
	CreateIndexBuffer(commandList, geometry);
	CreateSkinInfluenceBuffer(commandList, preparedData);
}

GpuMesh::~GpuMesh() noexcept = default;

std::span<const VertexData> GpuMesh::GetVertices() const noexcept
{
	return m_source.GetResource()->Geometry.vertices;
}

std::span<const std::uint32_t> GpuMesh::GetRayTracingHitIndices() const noexcept
{
	return m_source.GetResource()->Geometry.indices;
}

std::span<const VertexSkinInfluence> GpuMesh::GetSkinInfluences() const noexcept
{
	const auto& source = *m_source.GetResource();
	return source.Kind == SceneMeshKind::Skeletal ? std::span<const VertexSkinInfluence>(source.SkinInfluences) : std::span<const VertexSkinInfluence>{};
}

void GpuMesh::CreateVertexBuffer(RenderCommandList& commandList, const MeshData& meshData)
{
	RhiResourceService& resources = m_rhi.GetResourceService();
	const std::span<const VertexData> vertices{meshData.vertices};
	m_vertexBuffer.Upload(m_rhi, commandList, std::as_bytes(vertices), RhiBufferKind::Vertex, sizeof(VertexData), L"GpuMesh_VertexBuffer", L"GpuMesh_VertexUpload");

	m_vertexBufferView = RhiVertexBufferView{
		.BufferLocation = resources.GetResourceGpuVirtualAddress(m_vertexBuffer.GetResource()),
		.SizeInBytes = static_cast<std::uint32_t>(meshData.GetVertexBufferSize()),
		.StrideInBytes = sizeof(VertexData)
	};

	if (m_vertexBufferView.BufferLocation == 0)
	{
		Diagnostics::Fatal(g_gpuMeshLogger, __FILE__, __LINE__, "GPU mesh vertex buffer has no device address.");
	}
}

void GpuMesh::CreateIndexBuffer(RenderCommandList& commandList, const MeshData& meshData)
{
	RhiResourceService& resources = m_rhi.GetResourceService();
	const std::span<const std::uint32_t> indices{meshData.indices};
	m_indexBuffer.Upload(m_rhi, commandList, std::as_bytes(indices), RhiBufferKind::Index, 0, L"GpuMesh_IndexBuffer", L"GpuMesh_IndexUpload");

	m_indexBufferView = RhiIndexBufferView{
		.BufferLocation = resources.GetResourceGpuVirtualAddress(m_indexBuffer.GetResource()),
		.SizeInBytes = static_cast<std::uint32_t>(meshData.GetIndexBufferSize()),
		.Format = RhiIndexFormat::UInt32
	};

	if (m_indexBufferView.BufferLocation == 0)
	{
		Diagnostics::Fatal(g_gpuMeshLogger, __FILE__, __LINE__, "GPU mesh index buffer has no device address.");
	}
}

void GpuMesh::CreateSkinInfluenceBuffer(RenderCommandList& commandList, GpuMeshPreparedData& preparedData)
{
	const std::span<const VertexSkinInfluenceData> influences{preparedData.GpuSkinInfluences};

	m_skinInfluences.Upload(m_rhi, commandList, std::as_bytes(influences), RhiBufferKind::Structured, sizeof(VertexSkinInfluenceData), L"GpuMesh_SkinInfluences", L"GpuMesh_SkinInfluencesUpload");
}

void GpuMesh::Bind(RenderCommandList& commandList) const noexcept
{
	auto& resources = m_rhi.GetResourceService();
	commandList.TrackResource(resources.GetResourceHandle(m_vertexBuffer.GetResource()));
	commandList.TrackResource(resources.GetResourceHandle(m_indexBuffer.GetResource()));
	commandList.SetPrimitiveTopology(GetPrimitiveTopology());
	commandList.BindVertexBuffer(m_vertexBufferView);
	commandList.BindIndexBuffer(m_indexBufferView);
}

const RhiVertexInputDeclaration& GpuMesh::GetVertexInputDeclaration() const noexcept
{
	static const RhiVertexInputDeclaration declaration{
		.Bindings = {RhiVertexInputBinding{.Binding = 0, .StrideInBytes = sizeof(VertexData)}},
		.Elements =
		{
			RhiVertexInputElement{.Semantic = RhiVertexSemantic::Position, .Location = 0, .Binding = 0, .Format = RhiVertexElementFormat::Float3, .OffsetInBytes = offsetof(VertexData, position)},
			RhiVertexInputElement{.Semantic = RhiVertexSemantic::TexCoord, .Location = 1, .Binding = 0, .Format = RhiVertexElementFormat::Float2, .OffsetInBytes = offsetof(VertexData, uv)},
			RhiVertexInputElement{.Semantic = RhiVertexSemantic::Normal, .Location = 2, .Binding = 0, .Format = RhiVertexElementFormat::Float3, .OffsetInBytes = offsetof(VertexData, normal)},
			RhiVertexInputElement{.Semantic = RhiVertexSemantic::Tangent, .Location = 3, .Binding = 0, .Format = RhiVertexElementFormat::Float4, .OffsetInBytes = offsetof(VertexData, tangent)}
		},
		.BindingCount = 1,
		.ElementCount = 4
	};

	return declaration;
}

RhiIndexBufferView GpuMesh::GetIndexBufferView() const noexcept
{
	return m_indexBufferView;
}

RhiRayTracingGeometryDesc GpuMesh::GetRayTracingGeometry() const noexcept
{
	auto& resources = m_rhi.GetResourceService();
	const auto vertexResource = resources.GetResourceHandle(m_vertexBuffer.GetResource());
	const auto indexResource = resources.GetResourceHandle(m_indexBuffer.GetResource());

	return RhiRayTracingGeometryDesc{
		.VertexBuffer = RhiRayTracingBufferBinding{.Resource = vertexResource},
		.VertexStrideInBytes = m_vertexBufferView.StrideInBytes,
		.VertexCount = m_vertexCount,
		.IndexBuffer = RhiRayTracingBufferBinding{.Resource = indexResource},
		.IndexCount = m_indexCount,
		.IndexFormat = m_indexBufferView.Format,
		.bOpaque = true
	};
}
