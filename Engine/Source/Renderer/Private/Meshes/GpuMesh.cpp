// A mesh as the GPU holds it, described for every way the renderer draws or traces it.

#include "PCH.h"
#include "Meshes/GpuMesh.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RHI/Public/Commands/RhiCommandList.h"
#include "Meshes/GpuMeshPreparation.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"

#include <cstddef>
#include <span>
#include <utility>

GpuMesh::GpuMesh(DynamicRhi& dynamicRhi, RhiCommandList& commandList, ImmutableRenderMeshHandle source, const GpuMeshPreparedData& preparedData, RhiGpuDescriptorHandle staticSkinInfluences) :
	m_dynamicRhi(dynamicRhi),
	m_source(std::move(source)),
	m_skinInfluencesView(staticSkinInfluences),
	m_localBounds{.Min = preparedData.LocalBoundsMin, .Max = preparedData.LocalBoundsMax}
{
	const MeshData& geometry = m_source.GetResource()->Geometry;
	CreateVertexBuffer(commandList, geometry);
	CreateIndexBuffer(commandList, geometry);

	const std::span<const VertexSkinInfluenceData> influences{preparedData.GpuSkinInfluences};
	const bool bInfluencesEmpty = influences.empty();
	if (!bInfluencesEmpty)
	{
		m_skinInfluences.Upload(m_dynamicRhi, commandList, std::as_bytes(influences), RhiBufferKind::Structured, sizeof(VertexSkinInfluenceData), L"GpuMesh_SkinInfluences");
		m_skinInfluencesView = m_skinInfluences.GetShaderResourceView();
	}
}

std::span<const VertexData> GpuMesh::GetVertices() const noexcept
{
	const auto& vertices = m_source.GetResource()->Geometry.Vertices;
	return vertices;
}

std::span<const std::uint32_t> GpuMesh::GetRayTracingHitIndices() const noexcept
{
	const auto& rayTracingHitIndices = m_source.GetResource()->Geometry.Indices;
	return rayTracingHitIndices;
}

std::span<const VertexSkinInfluence> GpuMesh::GetSkinInfluences() const noexcept
{
	const Mesh& source = *m_source.GetResource();
	const auto skinInfluences = source.Kind == SceneMeshKind::Skeletal ? std::span<const VertexSkinInfluence>(source.SkinInfluences) : std::span<const VertexSkinInfluence>{};
	return skinInfluences;
}

void GpuMesh::CreateVertexBuffer(RhiCommandList& commandList, const MeshData& meshData)
{
	RhiResourceService& resources = m_dynamicRhi.GetResourceService();
	const std::span<const VertexData> vertices{meshData.Vertices};
	m_vertexBuffer.Upload(m_dynamicRhi, commandList, std::as_bytes(vertices), RhiBufferKind::Vertex, sizeof(VertexData), L"GpuMesh_VertexBuffer");

	const auto& vertexBufferResource = m_vertexBuffer.GetResource();
	const auto vertexBufferSize = meshData.GetVertexBufferSize();
	m_vertexBufferView = RhiVertexBufferView{
		.Resource = resources.GetResourceHandle(vertexBufferResource),
		.SizeInBytes = static_cast<std::uint32_t>(vertexBufferSize),
		.StrideInBytes = sizeof(VertexData)};
}

void GpuMesh::CreateIndexBuffer(RhiCommandList& commandList, const MeshData& meshData)
{
	RhiResourceService& resources = m_dynamicRhi.GetResourceService();
	const std::span<const std::uint32_t> indices{meshData.Indices};
	m_indexBuffer.Upload(m_dynamicRhi, commandList, std::as_bytes(indices), RhiBufferKind::Index, 0, L"GpuMesh_IndexBuffer");

	const auto& indexBufferResource = m_indexBuffer.GetResource();
	const auto indexBufferSize = meshData.GetIndexBufferSize();
	m_indexBufferView = RhiIndexBufferView{.Resource = resources.GetResourceHandle(indexBufferResource), .SizeInBytes = static_cast<std::uint32_t>(indexBufferSize), .Format = RhiIndexFormat::UInt32};
}

void GpuMesh::Bind(RhiCommandList& commandList) const noexcept
{
	commandList.BindVertexBuffer(m_vertexBufferView);
	commandList.BindIndexBuffer(m_indexBufferView);
}

const RhiVertexInputDeclaration& GpuMesh::GetVertexInputDeclaration() const noexcept
{
	static const RhiVertexInputDeclaration declaration{
		.Bindings = {RhiVertexInputBinding{.Binding = 0, .StrideInBytes = sizeof(VertexData)}},
		.Elements =
			{RhiVertexInputElement{.Semantic = RhiVertexSemantic::Position, .Location = 0, .Binding = 0, .Format = RhiVertexElementFormat::Float3, .OffsetInBytes = offsetof(VertexData, Position)},
				RhiVertexInputElement{.Semantic = RhiVertexSemantic::TexCoord, .Location = 1, .Binding = 0, .Format = RhiVertexElementFormat::Float2, .OffsetInBytes = offsetof(VertexData, Uv)},
				RhiVertexInputElement{.Semantic = RhiVertexSemantic::Normal, .Location = 2, .Binding = 0, .Format = RhiVertexElementFormat::Float3, .OffsetInBytes = offsetof(VertexData, Normal)},
				RhiVertexInputElement{.Semantic = RhiVertexSemantic::Tangent, .Location = 3, .Binding = 0, .Format = RhiVertexElementFormat::Float4, .OffsetInBytes = offsetof(VertexData, Tangent)},
				RhiVertexInputElement{.Semantic = RhiVertexSemantic::Color, .Location = 4, .Binding = 0, .Format = RhiVertexElementFormat::Float4, .OffsetInBytes = offsetof(VertexData, Color)}},
		.BindingCount = 1,
		.ElementCount = 5};

	return declaration;
}

RhiRayTracingGeometryDesc GpuMesh::GetRayTracingGeometry() const noexcept
{
	auto rayTracingGeometry = RhiRayTracingGeometryDesc{
		.VertexBuffer = RhiRayTracingBufferBinding{.Resource = m_vertexBufferView.Resource},
		.VertexStrideInBytes = m_vertexBufferView.StrideInBytes,
		.VertexCount = static_cast<std::uint32_t>(GetVertices().size()),
		.IndexBuffer = RhiRayTracingBufferBinding{.Resource = m_indexBufferView.Resource},
		.IndexCount = GetIndexCount(),
		.IndexFormat = m_indexBufferView.Format,
		.bOpaque = true};
	return rayTracingGeometry;
}
