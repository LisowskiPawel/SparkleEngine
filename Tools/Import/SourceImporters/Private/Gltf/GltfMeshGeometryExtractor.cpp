// Extracts the renderable geometry of one glTF primitive.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <span>
#include <utility>
#include <vector>

struct GltfPrimitiveAttributes final
{
	const cgltf_accessor* Positions = nullptr;
	const cgltf_accessor* Normals = nullptr;
	const cgltf_accessor* TextureCoordinates = nullptr;
	const cgltf_accessor* Tangents = nullptr;
	const cgltf_accessor* Colors = nullptr;
	const cgltf_accessor* Joints[2]{};
	const cgltf_accessor* Weights[2]{};
};

static const cgltf_accessor** FindDestination(GltfPrimitiveAttributes& attributes, const cgltf_attribute& source) noexcept
{
	const bool bPrimarySet = source.index == 0;
	const bool bSkinSet = source.index == 0 || source.index == 1;
	switch (source.type)
	{
		case cgltf_attribute_type_position:
			return bPrimarySet ? &attributes.Positions : nullptr;
		case cgltf_attribute_type_normal:
			return bPrimarySet ? &attributes.Normals : nullptr;
		case cgltf_attribute_type_tangent:
			return bPrimarySet ? &attributes.Tangents : nullptr;
		case cgltf_attribute_type_joints:
			return bSkinSet ? &attributes.Joints[source.index] : nullptr;
		case cgltf_attribute_type_weights:
			return bSkinSet ? &attributes.Weights[source.index] : nullptr;
		case cgltf_attribute_type_texcoord:
			return &attributes.TextureCoordinates;
		case cgltf_attribute_type_color:
			return &attributes.Colors;
		default:
			return nullptr;
	}
}

static GltfPrimitiveAttributes ReadAttributes(const cgltf_primitive& primitive, bool bNeedsTextureCoordinates)
{
	GltfPrimitiveAttributes attributes;
	for (const auto& source : std::span(primitive.attributes, primitive.attributes_count))
	{
		const auto destination = FindDestination(attributes, source);
		if (!destination)
		{
			throw Diagnostics::Error(std::format("unsupported vertex attribute '{}'", source.name));
		}
		const bool bAuxiliarySet = source.type == cgltf_attribute_type_texcoord || source.type == cgltf_attribute_type_color;
		if (!bAuxiliarySet || source.index == 0)
		{
			*destination = source.data;
		}
	}

	const bool bSurfaceComplete = attributes.Positions && attributes.Normals;
	const bool bCoordinatesComplete = attributes.TextureCoordinates || !bNeedsTextureCoordinates;
	const bool bPrimarySkinPaired = !attributes.Joints[0] == !attributes.Weights[0];
	const bool bSecondarySkinPaired = !attributes.Joints[1] == !attributes.Weights[1];
	const bool bSkinSetsPaired = bPrimarySkinPaired && bSecondarySkinPaired;
	const bool bVerticesComplete = bSurfaceComplete && bCoordinatesComplete;
	if (!bVerticesComplete || !bSkinSetsPaired)
	{
		throw Diagnostics::Error("incomplete position, normal, texture-coordinate or skin attributes");
	}
	return attributes;
}

// Zero when the authored vector has no unit length. NVIDIA's RTXPT Kitchen and Living Room hold a few of those.
static DirectX::XMFLOAT3 ReadNormal(const cgltf_accessor& normals, std::size_t index)
{
	const auto sourceNormal = GltfAccessorReader::ReadFloat3(normals, index);
	const auto normal = GltfCoordinateConverter::ConvertSpatialVector(sourceNormal);
	const auto direction = DirectX::XMLoadFloat3(&normal);
	if (std::abs(DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(direction)) - 1.0f) > 1.0e-3f)
	{
		return {};
	}
	DirectX::XMFLOAT3 unitNormal;
	DirectX::XMStoreFloat3(&unitNormal, DirectX::XMVector3Normalize(direction));
	return unitNormal;
}

static void PopulateVertices(const GltfPrimitiveAttributes& attributes, ImportedMeshPrimitive& primitive)
{
	const bool bRgbColors = attributes.Colors && attributes.Colors->type == cgltf_type_vec3;
	std::vector<VertexData>& vertices = primitive.geometry.vertices;
	vertices.resize(attributes.Positions->count);
	primitive.skinInfluences.resize(attributes.Joints[0] ? vertices.size() : 0);
	for (std::size_t index = 0; index < vertices.size(); ++index)
	{
		VertexData& vertex = vertices[index];
		const auto sourcePosition = GltfAccessorReader::ReadFloat3(*attributes.Positions, index);
		vertex.position = GltfCoordinateConverter::ConvertSpatialVector(sourcePosition);
		vertex.normal = ReadNormal(*attributes.Normals, index);
		if (attributes.TextureCoordinates)
		{
			vertex.uv = GltfAccessorReader::ReadFloat2(*attributes.TextureCoordinates, index);
		}
		if (bRgbColors)
		{
			const auto color = GltfAccessorReader::ReadFloat3(*attributes.Colors, index);
			vertex.color = {color.x, color.y, color.z, 1.0f};
		}
		else if (attributes.Colors)
		{
			vertex.color = GltfAccessorReader::ReadFloat4(*attributes.Colors, index);
		}
		if (attributes.Joints[0])
		{
			primitive.skinInfluences[index] = GltfSkinImporter::ReadSkinInfluence(attributes.Joints, attributes.Weights, index);
		}
	}
}

static void PopulateIndices(const cgltf_accessor* source, MeshData& geometry)
{
	geometry.indices.resize(source ? source->count : 0);
	const bool bIncomplete = geometry.indices.empty() || geometry.indices.size() % 3 != 0;
	const std::size_t unpackedCount = bIncomplete ? 0 : cgltf_accessor_unpack_indices(source, geometry.indices.data(), sizeof(std::uint32_t), geometry.indices.size());
	if (bIncomplete || unpackedCount != geometry.indices.size())
	{
		throw Diagnostics::Error("missing or incomplete triangle indices");
	}
	// Validation bounds dense index buffers but not values substituted by a sparse accessor.
	if (std::ranges::max(geometry.indices) >= geometry.vertices.size())
	{
		throw Diagnostics::Error("out-of-range triangle index");
	}
	for (std::size_t index = 0; index < geometry.indices.size(); index += 3)
	{
		std::swap(geometry.indices[index + 1], geometry.indices[index + 2]);
	}
}

static bool HasNormal(const VertexData& vertex) noexcept
{
	return vertex.normal.x != 0.0f || vertex.normal.y != 0.0f || vertex.normal.z != 0.0f;
}

// Triangles stand in for a normal the source leaves out (glTF 2.0, Meshes). The larger ones count more.
static void DeriveMissingNormals(MeshData& geometry)
{
	if (std::ranges::all_of(geometry.vertices, HasNormal))
	{
		return;
	}
	std::vector<DirectX::XMFLOAT3> triangleSums(geometry.vertices.size());
	for (std::size_t first = 0; first < geometry.indices.size(); first += 3)
	{
		const auto corners = std::span(geometry.indices).subspan(first, 3);
		const DirectX::XMVECTOR origin = DirectX::XMLoadFloat3(&geometry.vertices[corners[0]].position);
		const DirectX::XMVECTOR edge1 = DirectX::XMVectorSubtract(DirectX::XMLoadFloat3(&geometry.vertices[corners[1]].position), origin);
		const DirectX::XMVECTOR edge2 = DirectX::XMVectorSubtract(DirectX::XMLoadFloat3(&geometry.vertices[corners[2]].position), origin);
		const DirectX::XMVECTOR areaNormal = DirectX::XMVector3Cross(edge1, edge2);
		for (const std::uint32_t corner : corners)
		{
			const DirectX::XMVECTOR sum = DirectX::XMVectorAdd(DirectX::XMLoadFloat3(&triangleSums[corner]), areaNormal);
			DirectX::XMStoreFloat3(&triangleSums[corner], sum);
		}
	}
	for (std::size_t index = 0; index < geometry.vertices.size(); ++index)
	{
		VertexData& vertex = geometry.vertices[index];
		if (HasNormal(vertex))
		{
			continue;
		}
		DirectX::XMStoreFloat3(&vertex.normal, DirectX::XMVector3Normalize(DirectX::XMLoadFloat3(&triangleSums[index])));
		// Triangles without area are never seen, so any direction serves their vertices.
		if (!HasNormal(vertex))
		{
			vertex.normal = {0.0f, 1.0f, 0.0f};
		}
	}
}

static bool TryPopulateAuthoredTangents(const cgltf_accessor* tangents, std::span<VertexData> vertices)
{
	if (!tangents)
	{
		return false;
	}
	std::vector<DirectX::XMFLOAT4> authored(vertices.size());
	for (std::size_t index = 0; index < vertices.size(); ++index)
	{
		const auto sourceTangent = GltfAccessorReader::ReadFloat4(*tangents, index);
		const auto source = GltfCoordinateConverter::ConvertTangentFrame(sourceTangent);
		const auto tangent = GltfTangentGeneration::BuildAuthoredTangent(source, vertices[index].normal);
		if (!tangent)
		{
			return false;
		}
		authored[index] = *tangent;
	}
	for (std::size_t index = 0; index < vertices.size(); ++index)
	{
		vertices[index].tangent = authored[index];
	}
	return true;
}

ImportedMeshPrimitive ExtractGltfMeshGeometry(const cgltf_primitive& primitive, const ImportedMaterial* material)
{
	const auto textures = material ? std::span(material->textureSources) : std::span<const ImportedTextureSource>{};
	const GltfPrimitiveAttributes attributes = ReadAttributes(primitive, !textures.empty());
	ImportedMeshPrimitive imported;
	PopulateVertices(attributes, imported);
	PopulateIndices(primitive.indices, imported.geometry);
	DeriveMissingNormals(imported.geometry);

	const bool bAuthoredTangents = TryPopulateAuthoredTangents(attributes.Tangents, imported.geometry.vertices);
	const bool bNormalMapped = std::ranges::find(textures, TextureGroup::NormalMap, &ImportedTextureSource::textureGroup) != textures.end();
	if (!bAuthoredTangents && bNormalMapped)
	{
		GltfTangentGeneration::Generate(imported);
	}
	return imported;
}
