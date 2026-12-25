#include "Gltf/Geometry/GltfGeometryImporter.h"

#include "Gltf/Geometry/GltfMeshGeometryExtractor.h"
#include "Gltf/GltfAccessorReader.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Gltf/Animation/GltfSkinImporter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "SourceImporters/Public/Types/ImportedScene.h"

#include <cgltf.h>

#include <format>
#include <span>

namespace GltfGeometryImporter
{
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
		auto geometry = GltfMeshGeometryExtractor::ExtractMeshGeometry(primitive, material);
		return scene.AppendMeshPrimitive(std::move(geometry), meshIndex, primitiveIndex);
	}

	static void ImportPrimitive(
		const cgltf_data& data,
		const cgltf_node& node,
		std::uint32_t primitiveIndex,
		Assets::CookedSceneInstanceRecord instance,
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

		scene.meshInstances.push_back(instance);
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

		DirectX::XMStoreFloat4x4(&instance.worldTransform, nodeWorld);
		for (std::uint32_t primitiveIndex = 0; primitiveIndex < node.mesh->primitives_count; ++primitiveIndex)
		{
			try
			{
				ImportPrimitive(data, node, primitiveIndex, instance, scene);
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
