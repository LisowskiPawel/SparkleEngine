#include "Gltf/Geometry/GltfMeshGeometryExtractor.h"

#include "Gltf/GltfAccessorReader.h"
#include "Gltf/Geometry/GltfTangentGeneration.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Gltf/Animation/GltfSkinImporter.h"
#include "Gltf/Geometry/GltfVertexFrameBuilder.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Types/ImportedMaterial.h"

#include <cgltf.h>

#include <algorithm>
#include <array>
#include <limits>
#include <span>

namespace GltfMeshGeometryExtractor
{
	struct Attributes
	{
		const cgltf_accessor* Positions = nullptr;
		const cgltf_accessor* Normals = nullptr;
		const cgltf_accessor* TextureCoordinates = nullptr;
		const cgltf_accessor* Tangents = nullptr;
		const cgltf_accessor* Colors = nullptr;
		const cgltf_accessor* Joints0 = nullptr;
		const cgltf_accessor* Weights0 = nullptr;
		const cgltf_accessor* Joints1 = nullptr;
		const cgltf_accessor* Weights1 = nullptr;

		bool HasSkinInfluences() const noexcept { return Joints0 != nullptr && Weights0 != nullptr; }
	};

	struct AttributeField final
	{
		cgltf_attribute_type Type;
		int Index;
		const cgltf_accessor* Attributes::* Destination;
	};

	[[noreturn]] static void RejectAttributes()
	{
		throw Diagnostics::Error("glTF primitive contains unsupported or malformed vertex attributes.");
	}

	static Attributes ReadAttributes(const cgltf_primitive& primitive, bool bNeedsTextureCoordinates)
	{
		static constexpr std::array fields{
			AttributeField{cgltf_attribute_type_position, 0, &Attributes::Positions},
			AttributeField{cgltf_attribute_type_normal, 0, &Attributes::Normals},
			AttributeField{cgltf_attribute_type_texcoord, 0, &Attributes::TextureCoordinates},
			AttributeField{cgltf_attribute_type_tangent, 0, &Attributes::Tangents},
			AttributeField{cgltf_attribute_type_color, 0, &Attributes::Colors},
			AttributeField{cgltf_attribute_type_joints, 0, &Attributes::Joints0},
			AttributeField{cgltf_attribute_type_weights, 0, &Attributes::Weights0},
			AttributeField{cgltf_attribute_type_joints, 1, &Attributes::Joints1},
			AttributeField{cgltf_attribute_type_weights, 1, &Attributes::Weights1}
		};
		Attributes attributes;
		for (const auto& field : fields)
		{
			attributes.*field.Destination = cgltf_find_accessor(&primitive, field.Type, field.Index);
		}

		const auto* positions = attributes.Positions;
		const bool bPositionShape = positions && positions->type == cgltf_type_vec3;
		const bool bValidPositions = bPositionShape && positions->count <= (std::numeric_limits<std::uint32_t>::max)();
		const auto* coordinates = attributes.TextureCoordinates;
		const bool bValidNormals = attributes.Normals && attributes.Normals->type == cgltf_type_vec3;
		const bool bValidCoordinates = coordinates ? coordinates->type == cgltf_type_vec2 : !bNeedsTextureCoordinates;
		const bool bValidTangents = !attributes.Tangents || attributes.Tangents->type == cgltf_type_vec4;
		const bool bRgbOrNoColors = !attributes.Colors || attributes.Colors->type == cgltf_type_vec3;
		const bool bValidColors = bRgbOrNoColors || attributes.Colors->type == cgltf_type_vec4;
		const bool bPrimaryPaired = (attributes.Joints0 == nullptr) == (attributes.Weights0 == nullptr);
		const bool bSecondaryPaired = (attributes.Joints1 == nullptr) == (attributes.Weights1 == nullptr);
		const bool bValidBasis = bValidNormals && bValidTangents;
		const bool bValidSurface = bValidCoordinates && bValidColors;
		const bool bSkinSetsPaired = bPrimaryPaired && bSecondaryPaired;
		const bool bValidVertices = bValidPositions && bValidBasis && bValidSurface;
		if (!bValidVertices || !bSkinSetsPaired)
		{
			RejectAttributes();
		}

		// GltfScene has already admitted equal, nonempty accessor counts.
		for (const auto& attribute : std::span(primitive.attributes, primitive.attributes_count))
		{
			const bool bAuxiliarySet = attribute.type == cgltf_attribute_type_texcoord || attribute.type == cgltf_attribute_type_color;
			const bool bKnownField = bAuxiliarySet || std::ranges::any_of(
				fields,
				[&](const AttributeField& field) { return field.Type == attribute.type && field.Index == attribute.index; });
			if (!bKnownField)
			{
				RejectAttributes();
			}
		}
		return attributes;
	}

	static bool HasValidTangentFrame(std::span<const VertexData> vertices) noexcept
	{
		return std::ranges::all_of(vertices, [](const VertexData& vertex) { return GltfVertexFrameBuilder::IsTangentFrame(vertex.normal, vertex.tangent); });
	}

	static void PopulateVertices(const Attributes& attributes, std::uint32_t vertexCount, ImportedMeshGeometry& geometry)
	{
		for (std::uint32_t vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
		{
			VertexData& vertex = geometry.vertices[vertexIndex];
			const DirectX::XMFLOAT3 sourcePosition = GltfAccessorReader::ReadFloat3(attributes.Positions, vertexIndex);
			vertex.position = GltfCoordinateConverter::ConvertSpatialVector(sourcePosition);

			const DirectX::XMFLOAT3 sourceNormal = GltfAccessorReader::ReadFloat3(attributes.Normals, vertexIndex);
			vertex.normal = GltfVertexFrameBuilder::BuildNormal(GltfCoordinateConverter::ConvertSpatialVector(sourceNormal), vertexIndex);

			if (attributes.TextureCoordinates != nullptr)
			{
				vertex.uv = GltfAccessorReader::ReadFloat2(attributes.TextureCoordinates, vertexIndex);
			}

			if (attributes.Colors != nullptr)
			{
				if (attributes.Colors->type == cgltf_type_vec4)
				{
					vertex.color = GltfAccessorReader::ReadFloat4(attributes.Colors, vertexIndex);
				}
				else
				{
					const DirectX::XMFLOAT3 sourceColor = GltfAccessorReader::ReadFloat3(attributes.Colors, vertexIndex);
					vertex.color = {sourceColor.x, sourceColor.y, sourceColor.z, 1.0f};
				}
			}

			if (attributes.HasSkinInfluences())
			{
				geometry.skinInfluences[vertexIndex] = GltfSkinImporter::ReadSkinInfluence(*attributes.Joints0, *attributes.Weights0, attributes.Joints1, attributes.Weights1, vertexIndex);
			}
		}
	}

	static bool TryPopulateAuthoredTangents(const cgltf_accessor& tangents, std::span<VertexData> vertices)
	{
		try
		{
			for (std::size_t vertexIndex = 0; vertexIndex < vertices.size(); ++vertexIndex)
			{
				VertexData& vertex = vertices[vertexIndex];
				const DirectX::XMFLOAT4 sourceTangent = GltfAccessorReader::ReadFloat4(&tangents, vertexIndex);
				vertex.tangent = GltfVertexFrameBuilder::BuildAuthoredTangent(GltfCoordinateConverter::ConvertTangentFrame(sourceTangent), vertex.normal);
			}
			return true;
		}
		catch (const Diagnostics::Error&)
		{
			for (VertexData& vertex : vertices)
			{
				vertex.tangent = VertexData{}.tangent;
			}
			return false;
		}
	}

	static void PopulateIndices(const cgltf_primitive& primitive, std::uint32_t vertexCount, ImportedMeshGeometry& geometry)
	{
		geometry.indices = GltfAccessorReader::ReadIndices(primitive.indices);
		if (geometry.indices.size() < 3u || geometry.indices.size() % 3u != 0u)
		{
			throw Diagnostics::Error("glTF primitive contains incomplete triangle-index data.");
		}
		for (const std::uint32_t index : geometry.indices)
		{
			if (index >= vertexCount)
			{
				throw Diagnostics::Error("glTF primitive contains an out-of-range triangle index.");
			}
		}
		GltfCoordinateConverter::ConvertTriangleWinding(geometry.indices);
	}

	ImportedMeshGeometry ExtractMeshGeometry(const cgltf_primitive& primitive, const ImportedMaterial* material)
	{
		const auto textures = material ? std::span(material->textureSources) : std::span<const ImportedTextureSource>{};
		const Attributes attributes = ReadAttributes(primitive, !textures.empty());

		const std::uint32_t vertexCount = static_cast<std::uint32_t>(attributes.Positions->count);
		ImportedMeshGeometry geometry;
		geometry.vertices.resize(vertexCount);
		if (attributes.HasSkinInfluences())
		{
			geometry.skinInfluences.resize(vertexCount);
		}

		PopulateVertices(attributes, vertexCount, geometry);
		PopulateIndices(primitive, vertexCount, geometry);
		const bool bAuthoredTangentsImported = attributes.Tangents != nullptr && TryPopulateAuthoredTangents(*attributes.Tangents, geometry.vertices);
		const auto normalMap = std::ranges::find(textures, TextureGroup::NormalMap, &ImportedTextureSource::textureGroup);
		if (normalMap != textures.end())
		{
			if (bAuthoredTangentsImported && HasValidTangentFrame(geometry.vertices))
			{
				return geometry;
			}

			GltfTangentGeneration::Generate(geometry);
			if (!HasValidTangentFrame(geometry.vertices))
			{
				throw Diagnostics::Error("glTF tangent generation did not produce orthonormal vertex frames.");
			}
		}
		return geometry;
	}
}
