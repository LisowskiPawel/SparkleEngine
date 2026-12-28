// Extracts the renderable geometry of one glTF primitive.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <algorithm>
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
			const std::string message = std::format("unsupported vertex attribute '{}'", source.name);
			throw Diagnostics::Error(message);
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

static void PopulateVertices(const GltfPrimitiveAttributes& attributes, ImportedMeshPrimitive& primitive)
{
	const bool bRgbColors = attributes.Colors && attributes.Colors->type == cgltf_type_vec3;
	std::vector<VertexData>& vertices = primitive.Geometry.Vertices;
	vertices.resize(attributes.Positions->count);
	primitive.SkinInfluences.resize(attributes.Joints[0] ? vertices.size() : 0);
	for (std::size_t index = 0; index < vertices.size(); ++index)
	{
		VertexData& vertex = vertices[index];
		const auto sourcePosition = GltfAccessorReader::ReadFloat3(*attributes.Positions, index);
		vertex.Position = GltfCoordinateConverter::ConvertSpatialVector(sourcePosition);
		const auto sourceNormal = GltfAccessorReader::ReadFloat3(*attributes.Normals, index);
		vertex.Normal = GltfCoordinateConverter::ConvertSpatialVector(sourceNormal);
		if (attributes.Tangents)
		{
			const auto sourceTangent = GltfAccessorReader::ReadFloat4(*attributes.Tangents, index);
			vertex.Tangent = GltfCoordinateConverter::ConvertTangentFrame(sourceTangent);
		}
		if (attributes.TextureCoordinates)
		{
			vertex.Uv = GltfAccessorReader::ReadFloat2(*attributes.TextureCoordinates, index);
		}
		if (bRgbColors)
		{
			const auto color = GltfAccessorReader::ReadFloat3(*attributes.Colors, index);
			vertex.Color = {color.x, color.y, color.z, 1.0f};
		}
		else if (attributes.Colors)
		{
			vertex.Color = GltfAccessorReader::ReadFloat4(*attributes.Colors, index);
		}
		if (attributes.Joints[0])
		{
			primitive.SkinInfluences[index] = GltfSkinImporter::ReadSkinInfluence(attributes.Joints, attributes.Weights, index);
		}
	}
}

static void PopulateIndices(const cgltf_accessor* source, MeshData& geometry)
{
	geometry.Indices.resize(source ? source->count : 0);
	const bool bIncomplete = geometry.Indices.empty() || geometry.Indices.size() % 3 != 0;
	const std::size_t unpackedCount = bIncomplete ? 0 : cgltf_accessor_unpack_indices(source, geometry.Indices.data(), sizeof(std::uint32_t), geometry.Indices.size());
	if (bIncomplete || unpackedCount != geometry.Indices.size())
	{
		throw Diagnostics::Error("missing or incomplete triangle indices");
	}
	// Validation bounds dense index buffers but not values substituted by a sparse accessor.
	if (std::ranges::max(geometry.Indices) >= geometry.Vertices.size())
	{
		throw Diagnostics::Error("out-of-range triangle index");
	}
	for (std::size_t index = 0; index < geometry.Indices.size(); index += 3)
	{
		std::swap(geometry.Indices[index + 1], geometry.Indices[index + 2]);
	}
}

ImportedMeshPrimitive ExtractGltfMeshGeometry(const cgltf_primitive& primitive, const ImportedMaterial* material)
{
	const bool bTextured = material && !material->TextureSources.empty();
	const GltfPrimitiveAttributes attributes = ReadAttributes(primitive, bTextured);
	ImportedMeshPrimitive imported;
	PopulateVertices(attributes, imported);
	PopulateIndices(primitive.indices, imported.Geometry);

	const bool bNormalMapped = material && material->FindTexture(TextureGroup::NormalMap);
	if (!attributes.Tangents && bNormalMapped)
	{
		GltfTangentGeneration::Generate(imported.Geometry);
	}
	return imported;
}
