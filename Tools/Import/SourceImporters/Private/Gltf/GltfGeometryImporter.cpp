// Imports glTF mesh primitives and the instances that place them.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <format>
#include <span>
#include <utility>

static void RequireJointsInSkeleton(std::span<const VertexSkinInfluence> skinInfluences, const ImportedSkeleton& skeleton)
{
	for (const VertexSkinInfluence& influence : skinInfluences)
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

static std::uint32_t ResolveImportedPrimitive(const cgltf_primitive& primitive, std::uint32_t meshIndex, std::uint32_t primitiveIndex, std::uint32_t materialIndex, ImportedScene& scene)
{
	if (const std::optional<std::uint32_t> existing = scene.FindMeshPrimitive(meshIndex, primitiveIndex))
	{
		return *existing;
	}
	if (primitive.type != cgltf_primitive_type_triangles || primitive.has_draco_mesh_compression)
	{
		throw Diagnostics::Error("only uncompressed triangle lists are supported");
	}

	const ImportedMaterial* material = materialIndex == kInvalidSceneMaterialIndex ? nullptr : &scene.materials[materialIndex];
	ImportedMeshPrimitive imported = ExtractGltfMeshGeometry(primitive, material);
	imported.sourceMeshIndex = meshIndex;
	imported.sourcePrimitiveIndex = primitiveIndex;
	return scene.AppendMeshPrimitive(std::move(imported));
}

static void ImportPrimitive(const cgltf_data& data, const cgltf_node& node, std::uint32_t primitiveIndex, SceneInstanceDesc instance, ImportedScene& scene)
{
	const cgltf_primitive& primitive = node.mesh->primitives[primitiveIndex];
	const auto meshIndex = static_cast<std::uint32_t>(cgltf_mesh_index(&data, node.mesh));
	instance.materialAssetIndex = primitive.material ? static_cast<std::uint32_t>(cgltf_material_index(&data, primitive.material)) : kInvalidSceneMaterialIndex;
	instance.meshAssetIndex = ResolveImportedPrimitive(primitive, meshIndex, primitiveIndex, instance.materialAssetIndex, scene);
	if (instance.skeletonRefIndex != kInvalidSceneSkeletonIndex)
	{
		RequireJointsInSkeleton(scene.meshPrimitives[instance.meshAssetIndex].skinInfluences, scene.skeletons[instance.skeletonRefIndex]);
	}

	scene.meshInstances.push_back(instance);
}

static void ImportNode(const cgltf_data& data, const cgltf_node& node, ImportedScene& scene)
{
	SceneInstanceDesc instance{.sourceNodeIndex = static_cast<std::uint32_t>(cgltf_node_index(&data, &node))};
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

void ImportGltfGeometry(const cgltf_data& data, ImportedScene& importedScene)
{
	for (const cgltf_node& node : std::span(data.nodes, data.nodes_count))
	{
		if (node.mesh && IsInDisplayedScene(data, node))
		{
			ImportNode(data, node, importedScene);
		}
	}
}
