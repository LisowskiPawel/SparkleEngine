#include "Gltf/Geometry/GltfGeometryImporter.h"

#include "Gltf/Geometry/GltfMeshGeometryExtractor.h"
#include "Gltf/Geometry/GltfMeshInstancingImporter.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Gltf/Animation/GltfSkinImporter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Types/ImportedScene.h"

#include <cgltf.h>

#include <format>

namespace GltfGeometryImporter
{
	struct GltfMeshNode final
	{
		const cgltf_data& Data;
		const cgltf_node& Node;
		const GltfMeshGpuInstancingTransforms* MeshGpuInstancingTransforms = nullptr;
		DirectX::XMMATRIX WorldTransform;
		ImportedSkeletonIndex SkeletonIndex = kInvalidImportedSkeletonIndex;
		std::uint32_t NodeIndex = 0;
	};

	static std::string BuildPrimitiveLabel(const cgltf_node& node, std::size_t primitiveIndex)
	{
		const std::string nodeName = node.name ? node.name : std::string("<unnamed-node>");
		return std::format("node '{}' primitive {}", nodeName, primitiveIndex);
	}

	static ImportedMeshPrimitiveIndex ResolveImportedPrimitive(
		const GltfMeshNode& context,
		const cgltf_primitive& primitive,
		std::uint32_t primitiveIndex,
		ImportedMaterialIndex materialIndex,
		std::string_view primitiveLabel,
		ImportedScene& importedScene)
	{
		if (primitive.type != cgltf_primitive_type_triangles || primitive.has_draco_mesh_compression)
		{
			throw Diagnostics::Error(std::format("glTF {} {}.", primitiveLabel, primitive.has_draco_mesh_compression ? "uses unsupported Draco compression" : "is not a triangle primitive"));
		}

		const std::uint32_t sourceMeshIndex = static_cast<std::uint32_t>(cgltf_mesh_index(&context.Data, context.Node.mesh));
		const ImportedMeshPrimitiveIndex existing = importedScene.FindMeshPrimitive(sourceMeshIndex, primitiveIndex);
		if (existing != kInvalidImportedMeshPrimitiveIndex)
		{
			return existing;
		}

		ImportedMeshGeometry meshGeometry;
		try
		{
			const auto* material = materialIndex == Assets::kInvalidCookedMaterialAssetIndex ? nullptr : &importedScene.materials[materialIndex];
			meshGeometry = GltfMeshGeometryExtractor::ExtractMeshGeometry(primitive, material);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("glTF {} geometry import failed: {}", primitiveLabel, error.what()));
		}

		ImportedMeshPrimitive primitiveEntry;
		primitiveEntry.geometry = std::move(meshGeometry);
		primitiveEntry.sourceMeshIndex = sourceMeshIndex;
		primitiveEntry.sourcePrimitiveIndex = primitiveIndex;
		if (const char* name = context.Node.mesh->name)
		{
			primitiveEntry.sourceMeshName = name;
		}
		const ImportedMeshPrimitiveIndex importedPrimitiveIndex = static_cast<ImportedMeshPrimitiveIndex>(importedScene.meshPrimitives.size());
		importedScene.meshPrimitives.push_back(std::move(primitiveEntry));
		return importedPrimitiveIndex;
	}

	static void ValidateSkinInfluences(const ImportedMeshGeometry& geometry, const ImportedSkeleton& skeleton, std::string_view primitiveLabel)
	{
		for (const VertexSkinInfluence& influence : geometry.skinInfluences)
		{
			for (std::size_t influenceIndex = 0; influenceIndex < 8u; ++influenceIndex)
			{
				if (influence.jointWeights[influenceIndex] > 0.0f && influence.jointIndices[influenceIndex] >= skeleton.joints.size())
				{
					throw Diagnostics::Error(std::format("glTF {} has skin influences outside its bound skeleton.", primitiveLabel));
				}
			}
		}
	}

	static void ValidateDeformation(const ImportedMeshGeometry& geometry, ImportedSkeletonIndex skeletonIndex, std::string_view primitiveLabel, const ImportedScene& scene)
	{
		if (geometry.HasSkinInfluences())
		{
			if (skeletonIndex == kInvalidImportedSkeletonIndex || skeletonIndex >= scene.skeletons.size())
			{
				throw Diagnostics::Error(std::format("glTF {} has skin influences without a bound skeleton.", primitiveLabel));
			}
			ValidateSkinInfluences(geometry, scene.skeletons[skeletonIndex], primitiveLabel);
		}
	}

	static void AppendInstances(const GltfMeshNode& context, ImportedMeshPrimitiveIndex primitiveIndex, ImportedMaterialIndex materialIndex, ImportedScene& importedScene)
	{
		static_assert(kInvalidImportedSkeletonIndex == Assets::kInvalidCookedSceneSkeletonRefIndex);
		Assets::CookedSceneInstanceRecord instance{
			.meshAssetIndex = primitiveIndex,
			.materialAssetIndex = materialIndex,
			.skeletonRefIndex = context.SkeletonIndex,
			.sourceNodeIndex = context.NodeIndex
		};
		if (context.MeshGpuInstancingTransforms == nullptr)
		{
			DirectX::XMStoreFloat4x4(&instance.worldTransform, context.WorldTransform);
			importedScene.meshInstances.push_back(std::move(instance));
			return;
		}

		const GltfMeshGpuInstancingTransforms& transforms = *context.MeshGpuInstancingTransforms;
		instance.groupIndex = static_cast<std::uint32_t>(importedScene.meshInstanceGroups.size());
		const auto firstInstanceIndex = static_cast<std::uint32_t>(importedScene.meshInstances.size());
		for (std::size_t instanceIndex = 0; instanceIndex < transforms.instanceCount; ++instanceIndex)
		{
			const DirectX::XMMATRIX authoredTransform = GltfMeshInstancingImporter::BuildMeshGpuInstancingTransform(transforms, instanceIndex);
			const DirectX::XMMATRIX worldTransform = authoredTransform * context.WorldTransform;
			DirectX::XMStoreFloat4x4(&instance.worldTransform, worldTransform);
			importedScene.meshInstances.push_back(instance);
		}

		importedScene.meshInstanceGroups.push_back(
			Assets::CookedSceneInstanceGroupRecord{
				.meshAssetIndex = primitiveIndex,
				.materialAssetIndex = materialIndex,
				.firstInstance = firstInstanceIndex,
				.instanceCount = static_cast<std::uint32_t>(transforms.instanceCount),
				.groupKind = SceneMeshInstanceGroupKind::AuthoredInstanceGroup
			});
	}

	static ImportedMaterialIndex ResolveMaterialIndex(const cgltf_data& data, const cgltf_primitive& primitive, std::string_view primitiveLabel, const ImportedScene& importedScene)
	{
		if (primitive.material == nullptr || importedScene.materials.empty())
		{
			return Assets::kInvalidCookedMaterialAssetIndex;
		}

		const std::uint32_t materialIndex = static_cast<std::uint32_t>(primitive.material - data.materials);
		if (materialIndex >= importedScene.materials.size())
		{
			throw Diagnostics::Error(std::format("glTF {} references unknown material index {}.", primitiveLabel, materialIndex));
		}

		return materialIndex;
	}

	static void ImportPrimitive(const GltfMeshNode& context, const cgltf_primitive& primitive, std::uint32_t primitiveIndex, ImportedScene& importedScene)
	{
		const std::string primitiveLabel = BuildPrimitiveLabel(context.Node, primitiveIndex);
		const ImportedMaterialIndex materialIndex = ResolveMaterialIndex(context.Data, primitive, primitiveLabel, importedScene);
		const ImportedMeshPrimitiveIndex importedPrimitiveIndex = ResolveImportedPrimitive(context, primitive, primitiveIndex, materialIndex, primitiveLabel, importedScene);

		const ImportedMeshGeometry& geometry = importedScene.meshPrimitives[importedPrimitiveIndex].geometry;
		ValidateDeformation(geometry, context.SkeletonIndex, primitiveLabel, importedScene);

		AppendInstances(context, importedPrimitiveIndex, materialIndex, importedScene);
	}

	static void ImportNode(const cgltf_data& data, const cgltf_node& node, std::uint32_t nodeIndex, ImportedScene& importedScene)
	{
		if (node.mesh == nullptr)
		{
			return;
		}

		GltfMeshGpuInstancingTransforms meshGpuInstancingTransforms;
		const std::string nodeLabel = node.name != nullptr ? node.name : std::format("node {}", nodeIndex);
		const bool bHasMeshGpuInstancing = node.has_mesh_gpu_instancing && node.mesh_gpu_instancing.attributes_count > 0;
		if (bHasMeshGpuInstancing)
		{
			meshGpuInstancingTransforms = GltfMeshInstancingImporter::ReadMeshGpuInstancingTransforms(node, nodeLabel);
		}

		const ImportedSkeletonIndex skeletonIndex = node.skin != nullptr ? GltfSkinImporter::ImportSkeleton(data, *node.skin, importedScene) : kInvalidImportedSkeletonIndex;
		const auto worldTransform = node.skin == nullptr
			? GltfCoordinateConverter::ComputeNodeWorldTransform(&node)
			: DirectX::XMLoadFloat4x4(&importedScene.skeletons[skeletonIndex].skinReferenceToWorld);

		const GltfMeshNode context{
			.Data = data,
			.Node = node,
			.MeshGpuInstancingTransforms = bHasMeshGpuInstancing ? &meshGpuInstancingTransforms : nullptr,
			.WorldTransform = worldTransform,
			.SkeletonIndex = skeletonIndex,
			.NodeIndex = nodeIndex
		};

		for (cgltf_size primitiveIndex = 0; primitiveIndex < node.mesh->primitives_count; ++primitiveIndex)
		{
			ImportPrimitive(context, node.mesh->primitives[primitiveIndex], static_cast<std::uint32_t>(primitiveIndex), importedScene);
		}
	}
}

void GltfGeometryImporter::ImportGeometry(const cgltf_data& data, ImportedScene& importedScene)
{
	for (cgltf_size nodeIndex = 0; nodeIndex < data.nodes_count; ++nodeIndex)
	{
		const cgltf_node& node = data.nodes[nodeIndex];
		ImportNode(data, node, static_cast<std::uint32_t>(nodeIndex), importedScene);
	}
}
