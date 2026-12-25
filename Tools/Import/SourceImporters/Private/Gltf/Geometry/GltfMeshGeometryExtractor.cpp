#include "Gltf/Geometry/GltfMeshGeometryExtractor.h"

#include "Gltf/GltfAccessorReader.h"
#include "Gltf/Geometry/GltfTangentGeneration.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Gltf/Animation/GltfSkinImporter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "SourceImporters/Public/Types/ImportedMaterial.h"

#include <cgltf.h>

#include <algorithm>
#include <format>
#include <span>

namespace GltfMeshGeometryExtractor
{
	struct Attributes final
	{
		const cgltf_accessor* Positions = nullptr;
		const cgltf_accessor* Normals = nullptr;
		const cgltf_accessor* TextureCoordinates = nullptr;
		const cgltf_accessor* Tangents = nullptr;
		const cgltf_accessor* Colors = nullptr;
		const cgltf_accessor* Joints[2]{};
		const cgltf_accessor* Weights[2]{};
	};

	static const cgltf_accessor** FindDestination(Attributes& attributes, const cgltf_attribute& source) noexcept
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

	static Attributes ReadAttributes(const cgltf_primitive& primitive, bool bNeedsTextureCoordinates)
	{
		Attributes attributes;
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

	static DirectX::XMFLOAT3 ReadNormal(const cgltf_accessor& normals, std::size_t index)
	{
		const auto sourceNormal = GltfAccessorReader::ReadFloat3(normals, index);
		const auto normal = GltfCoordinateConverter::ConvertSpatialVector(sourceNormal);
		const auto direction = DirectX::XMLoadFloat3(&normal);
		if (std::abs(DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(direction)) - 1.0f) > 1.0e-3f)
		{
			throw Diagnostics::Error(std::format("vertex {} has a non-unit normal; repair the source mesh", index));
		}
		DirectX::XMFLOAT3 unitNormal;
		DirectX::XMStoreFloat3(&unitNormal, DirectX::XMVector3Normalize(direction));
		return unitNormal;
	}

	static void PopulateVertices(const Attributes& attributes, ImportedMeshGeometry& geometry)
	{
		const bool bRgbColors = attributes.Colors && attributes.Colors->type == cgltf_type_vec3;
		geometry.vertices.resize(attributes.Positions->count);
		geometry.skinInfluences.resize(attributes.Joints[0] ? geometry.vertices.size() : 0);
		for (std::size_t index = 0; index < geometry.vertices.size(); ++index)
		{
			VertexData& vertex = geometry.vertices[index];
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
				geometry.skinInfluences[index] = GltfSkinImporter::ReadSkinInfluence(attributes.Joints, attributes.Weights, index);
			}
		}
	}

	static void PopulateIndices(const cgltf_accessor* source, ImportedMeshGeometry& geometry)
	{
		geometry.indices.resize(source ? source->count : 0);
		const bool bIncomplete = geometry.indices.empty() || geometry.indices.size() % 3 != 0;
		if (bIncomplete || cgltf_accessor_unpack_indices(source, geometry.indices.data(), sizeof(std::uint32_t), geometry.indices.size()) != geometry.indices.size())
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

	ImportedMeshGeometry ExtractMeshGeometry(const cgltf_primitive& primitive, const ImportedMaterial* material)
	{
		const auto textures = material ? std::span(material->textureSources) : std::span<const ImportedTextureSource>{};
		const Attributes attributes = ReadAttributes(primitive, !textures.empty());
		ImportedMeshGeometry geometry;
		PopulateVertices(attributes, geometry);
		PopulateIndices(primitive.indices, geometry);

		const bool bNormalMapped = std::ranges::find(textures, TextureGroup::NormalMap, &ImportedTextureSource::textureGroup) != textures.end();
		if (!TryPopulateAuthoredTangents(attributes.Tangents, geometry.vertices) && bNormalMapped)
		{
			GltfTangentGeneration::Generate(geometry);
		}
		return geometry;
	}
}
