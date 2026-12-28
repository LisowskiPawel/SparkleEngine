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
		for (std::size_t index = 0; index < std::size(influence.JointIndices); ++index)
		{
			if (influence.JointWeights[index] > 0.0f && influence.JointIndices[index] >= skeleton.Joints.size())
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

	const ImportedMaterial* material = materialIndex == kInvalidSceneMaterialIndex ? nullptr : &scene.Materials[materialIndex];
	ImportedMeshPrimitive imported = ExtractGltfMeshGeometry(primitive, material);
	imported.SourceMeshIndex = meshIndex;
	imported.SourcePrimitiveIndex = primitiveIndex;
	return scene.AppendMeshPrimitive(std::move(imported));
}

static void ImportPrimitive(const cgltf_data& data, const cgltf_node& node, std::uint32_t primitiveIndex, SceneInstanceDesc instance, ImportedScene& scene)
{
	const cgltf_primitive& primitive = node.mesh->primitives[primitiveIndex];
	const auto sourceMeshIndex = cgltf_mesh_index(&data, node.mesh);
	const auto meshIndex = static_cast<std::uint32_t>(sourceMeshIndex);
	instance.MaterialAssetIndex = primitive.material ? static_cast<std::uint32_t>(cgltf_material_index(&data, primitive.material)) : kInvalidSceneMaterialIndex;
	instance.MeshAssetIndex = ResolveImportedPrimitive(primitive, meshIndex, primitiveIndex, instance.MaterialAssetIndex, scene);
	if (instance.SkeletonRefIndex != kInvalidSceneSkeletonIndex)
	{
		RequireJointsInSkeleton(scene.MeshPrimitives[instance.MeshAssetIndex].SkinInfluences, scene.Skeletons[instance.SkeletonRefIndex]);
	}

	scene.MeshInstances.push_back(instance);
}

static void ImportNode(const cgltf_data& data, const cgltf_node& node, ImportedScene& scene)
{
	const auto nodeIndex = cgltf_node_index(&data, &node);
	SceneInstanceDesc instance{.SourceNodeIndex = static_cast<std::uint32_t>(nodeIndex)};
	auto nodeWorld = GltfCoordinateConverter::ComputeNodeWorldTransform(node);
	if (node.skin)
	{
		instance.SkeletonRefIndex = GltfSkinImporter::ImportSkeleton(data, *node.skin, scene);
		nodeWorld = DirectX::XMLoadFloat4x4(&scene.Skeletons[instance.SkeletonRefIndex].SkinReferenceToWorld);
	}

	DirectX::XMStoreFloat4x4(&instance.WorldTransform, nodeWorld);
	for (std::uint32_t primitiveIndex = 0; primitiveIndex < node.mesh->primitives_count; ++primitiveIndex)
	{
		try
		{
			ImportPrimitive(data, node, primitiveIndex, instance, scene);
		}
		catch (const Diagnostics::Error& error)
		{
			const char* reason = error.what();
			const std::string message = std::format("glTF node '{}' primitive {}: {}.", node.name ? node.name : "<unnamed-node>", primitiveIndex, reason);
			throw Diagnostics::Error(message);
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
