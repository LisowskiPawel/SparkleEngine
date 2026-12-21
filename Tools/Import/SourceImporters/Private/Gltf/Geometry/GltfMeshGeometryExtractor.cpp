#include "Gltf/Geometry/GltfMeshGeometryExtractor.h"

#include "Gltf/GltfAccessorReader.h"
#include "Gltf/Geometry/GltfMikkTangentContext.h"
#include "Gltf/Geometry/GltfTangentVertexRemapper.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Gltf/Animation/GltfSkinImporter.h"
#include "Gltf/Geometry/GltfVertexFrameBuilder.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Types/ImportedMaterial.h"

#include <cgltf.h>

#include <algorithm>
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

	static Attributes CollectAttributes(const cgltf_primitive& primitive) noexcept
	{
		return Attributes{
			.Positions = cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0),
			.Normals = cgltf_find_accessor(&primitive, cgltf_attribute_type_normal, 0),
			.TextureCoordinates = cgltf_find_accessor(&primitive, cgltf_attribute_type_texcoord, 0),
			.Tangents = cgltf_find_accessor(&primitive, cgltf_attribute_type_tangent, 0),
			.Colors = cgltf_find_accessor(&primitive, cgltf_attribute_type_color, 0),
			.Joints0 = cgltf_find_accessor(&primitive, cgltf_attribute_type_joints, 0),
			.Weights0 = cgltf_find_accessor(&primitive, cgltf_attribute_type_weights, 0),
			.Joints1 = cgltf_find_accessor(&primitive, cgltf_attribute_type_joints, 1),
			.Weights1 = cgltf_find_accessor(&primitive, cgltf_attribute_type_weights, 1)
		};
	}

	static bool HasValidTangentFrame(std::span<const VertexData> vertices) noexcept
	{
		return std::ranges::all_of(vertices, [](const VertexData& vertex) { return GltfVertexFrameBuilder::IsTangentFrame(vertex.normal, vertex.tangent); });
	}

	static bool SupportsAttribute(const cgltf_attribute& attribute) noexcept
	{
		switch (attribute.type)
		{
			case cgltf_attribute_type_position:
			case cgltf_attribute_type_normal:
			case cgltf_attribute_type_tangent:
				return attribute.index == 0;
			case cgltf_attribute_type_texcoord:
			case cgltf_attribute_type_color:
				return true;
			case cgltf_attribute_type_joints:
			case cgltf_attribute_type_weights:
				return attribute.index == 0 || attribute.index == 1;
			default:
				return false;
		}
	}

	static void ValidateAttributes(const cgltf_primitive& primitive, const Attributes& attributes, bool bNeedsTextureCoordinates)
	{
		const auto* positions = attributes.Positions;
		const auto* coordinates = attributes.TextureCoordinates;
		const bool bPositionShape = positions && positions->type == cgltf_type_vec3;
		const bool bHasVertices = bPositionShape && positions->count != 0;
		const bool bValidPositions = bHasVertices && positions->count <= (std::numeric_limits<std::uint32_t>::max)();
		const bool bValidNormals = attributes.Normals && attributes.Normals->type == cgltf_type_vec3;
		const bool bValidCoordinates = coordinates ? coordinates->type == cgltf_type_vec2 : !bNeedsTextureCoordinates;
		const bool bValidTangents = !attributes.Tangents || attributes.Tangents->type == cgltf_type_vec4;
		const bool bRgbOrNoColors = !attributes.Colors || attributes.Colors->type == cgltf_type_vec3;
		const bool bValidColors = bRgbOrNoColors || attributes.Colors->type == cgltf_type_vec4;
		const bool bPrimaryPaired = (attributes.Joints0 == nullptr) == (attributes.Weights0 == nullptr);
		const bool bSecondaryPaired = (attributes.Joints1 == nullptr) == (attributes.Weights1 == nullptr);
		const bool bValidBasis = bValidPositions && bValidNormals;
		const bool bValidTangentFrame = bValidCoordinates && bValidTangents;
		const bool bValidVertex = bValidBasis && bValidTangentFrame;
		const bool bValidShape = bValidVertex && bValidColors;
		const bool bSkinSetsPaired = bPrimaryPaired && bSecondaryPaired;
		if (!bValidShape || !bSkinSetsPaired)
		{
			throw Diagnostics::Error("glTF primitive contains unsupported or malformed vertex attributes.");
		}

		for (const auto& attribute : std::span(primitive.attributes, primitive.attributes_count))
		{
			const bool bSupportedAccessor = SupportsAttribute(attribute) && attribute.data;
			if (!bSupportedAccessor || attribute.data->count != positions->count)
			{
				throw Diagnostics::Error("glTF primitive contains unsupported or malformed vertex attributes.");
			}
		}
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
		const Attributes attributes = CollectAttributes(primitive);
		ValidateAttributes(primitive, attributes, !textures.empty());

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

			const auto cornerTangents = GltfMikkTangentContext(geometry.vertices, geometry.indices).Generate();
			GltfTangentVertexRemapper::Apply(geometry, cornerTangents);
			if (!HasValidTangentFrame(geometry.vertices))
			{
				throw Diagnostics::Error("glTF tangent generation did not produce orthonormal vertex frames.");
			}
		}
		return geometry;
	}
}
