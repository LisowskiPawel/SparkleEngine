#include "Gltf/Geometry/GltfGeometryImporter.h"

#include "Gltf/Geometry/GltfMeshGeometryExtractor.h"
#include "Gltf/GltfAccessorReader.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Gltf/Animation/GltfSkinImporter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Types/ImportedScene.h"

#include <cgltf.h>

#include <algorithm>
#include <format>
#include <span>
#include <string_view>

namespace GltfGeometryImporter
{
	static const cgltf_accessor* FindInstanceAttribute(const cgltf_mesh_gpu_instancing& instancing, std::string_view name) noexcept
	{
		const auto attributes = std::span(instancing.attributes, instancing.attributes_count);
		const auto found = std::ranges::find_if(attributes, [name](const cgltf_attribute& attribute) { return name == attribute.name; });
		return found == attributes.end() ? nullptr : found->data;
	}

	// Reads EXT_mesh_gpu_instancing; cgltf_validate admits equal counts across its attributes.
	static std::vector<DirectX::XMFLOAT4X4> ReadInstanceTransforms(const cgltf_mesh_gpu_instancing& instancing, DirectX::FXMMATRIX nodeWorld)
	{
		const auto* translations = FindInstanceAttribute(instancing, "TRANSLATION");
		const auto* rotations = FindInstanceAttribute(instancing, "ROTATION");
		const auto* scales = FindInstanceAttribute(instancing, "SCALE");
		std::vector<DirectX::XMFLOAT4X4> transforms(instancing.attributes[0].data->count);
		for (std::size_t index = 0; index < transforms.size(); ++index)
		{
			const auto translation = translations ? GltfAccessorReader::ReadFloat3(*translations, index) : DirectX::XMFLOAT3{};
			const auto rotation = rotations ? GltfAccessorReader::ReadFloat4(*rotations, index) : DirectX::XMFLOAT4{0.0f, 0.0f, 0.0f, 1.0f};
			const auto scale = scales ? GltfAccessorReader::ReadFloat3(*scales, index) : DirectX::XMFLOAT3{1.0f, 1.0f, 1.0f};
			const auto local = DirectX::XMMatrixAffineTransformation(DirectX::XMLoadFloat3(&scale), DirectX::XMVectorZero(), DirectX::XMLoadFloat4(&rotation), DirectX::XMLoadFloat3(&translation));
			DirectX::XMStoreFloat4x4(&transforms[index], GltfCoordinateConverter::ConvertMatrix(local) * nodeWorld);
		}
		return transforms;
	}

	static void RequireJointsInSkeleton(const ImportedMeshGeometry& geometry, const ImportedSkeleton& skeleton)
	{
		for (const VertexSkinInfluence& influence : geometry.skinInfluences)
		{
			for (std::size_t index = 0; index < std::size(influence.jointIndices); ++index)
			{
				if (influence.jointWeights[index] > 0.0f && influence.jointIndices[index] >= skeleton.joints.size())
				{
					throw Diagnostics::Error("skin influences reach outside the bound skeleton");
				}
			}
		}
	}

	static ImportedMeshPrimitiveIndex ResolveImportedPrimitive(
		const cgltf_primitive& primitive,
		std::uint32_t meshIndex,
		std::uint32_t primitiveIndex,
		ImportedMaterialIndex materialIndex,
		ImportedScene& scene)
	{
		const auto existing = scene.FindMeshPrimitive(meshIndex, primitiveIndex);
		if (existing != kInvalidImportedMeshPrimitiveIndex)
		{
			return existing;
		}
		if (primitive.type != cgltf_primitive_type_triangles || primitive.has_draco_mesh_compression)
		{
			throw Diagnostics::Error("only uncompressed triangle lists are supported");
		}
		const auto* material = materialIndex == Assets::kInvalidCookedMaterialAssetIndex ? nullptr : &scene.materials[materialIndex];
		return scene.AppendMeshPrimitive(GltfMeshGeometryExtractor::ExtractMeshGeometry(primitive, material), meshIndex, primitiveIndex);
	}

	static void ImportPrimitive(
		const cgltf_data& data,
		const cgltf_node& node,
		std::uint32_t primitiveIndex,
		Assets::CookedSceneInstanceRecord instance,
		std::span<const DirectX::XMFLOAT4X4> transforms,
		ImportedScene& scene)
	{
		const cgltf_primitive& primitive = node.mesh->primitives[primitiveIndex];
		const auto meshIndex = static_cast<std::uint32_t>(cgltf_mesh_index(&data, node.mesh));
		instance.materialAssetIndex = primitive.material ? static_cast<ImportedMaterialIndex>(cgltf_material_index(&data, primitive.material)) : Assets::kInvalidCookedMaterialAssetIndex;
		instance.meshAssetIndex = ResolveImportedPrimitive(primitive, meshIndex, primitiveIndex, instance.materialAssetIndex, scene);
		if (instance.skeletonRefIndex != kInvalidImportedSkeletonIndex)
		{
			RequireJointsInSkeleton(scene.meshPrimitives[instance.meshAssetIndex].geometry, scene.skeletons[instance.skeletonRefIndex]);
		}

		if (node.has_mesh_gpu_instancing)
		{
			instance.groupIndex = static_cast<std::uint32_t>(scene.meshInstanceGroups.size());
			scene.meshInstanceGroups.push_back(
				{
					.meshAssetIndex = instance.meshAssetIndex,
					.materialAssetIndex = instance.materialAssetIndex,
					.firstInstance = static_cast<std::uint32_t>(scene.meshInstances.size()),
					.instanceCount = static_cast<std::uint32_t>(transforms.size()),
					.groupKind = SceneMeshInstanceGroupKind::AuthoredInstanceGroup
				});
		}
		for (const auto& transform : transforms)
		{
			instance.worldTransform = transform;
			scene.meshInstances.push_back(instance);
		}
	}

	static void ImportNode(const cgltf_data& data, const cgltf_node& node, ImportedScene& scene)
	{
		static_assert(kInvalidImportedSkeletonIndex == Assets::kInvalidCookedSceneSkeletonRefIndex);
		Assets::CookedSceneInstanceRecord instance{.sourceNodeIndex = static_cast<std::uint32_t>(cgltf_node_index(&data, &node))};
		auto nodeWorld = GltfCoordinateConverter::ComputeNodeWorldTransform(node);
		if (node.skin)
		{
			instance.skeletonRefIndex = GltfSkinImporter::ImportSkeleton(data, *node.skin, scene);
			nodeWorld = DirectX::XMLoadFloat4x4(&scene.skeletons[instance.skeletonRefIndex].skinReferenceToWorld);
		}

		std::vector<DirectX::XMFLOAT4X4> transforms(1);
		DirectX::XMStoreFloat4x4(&transforms.front(), nodeWorld);
		if (node.has_mesh_gpu_instancing)
		{
			transforms = ReadInstanceTransforms(node.mesh_gpu_instancing, nodeWorld);
		}
		for (std::uint32_t primitiveIndex = 0; primitiveIndex < node.mesh->primitives_count; ++primitiveIndex)
		{
			try
			{
				ImportPrimitive(data, node, primitiveIndex, instance, transforms, scene);
			}
			catch (const Diagnostics::Error& error)
			{
				throw Diagnostics::Error(std::format("glTF node '{}' primitive {}: {}.", node.name ? node.name : "<unnamed-node>", primitiveIndex, error.what()));
			}
		}
	}

	void ImportGeometry(const cgltf_data& data, ImportedScene& importedScene)
	{
		for (const cgltf_node& node : std::span(data.nodes, data.nodes_count))
		{
			if (node.mesh)
			{
				ImportNode(data, node, importedScene);
			}
		}
	}
}
