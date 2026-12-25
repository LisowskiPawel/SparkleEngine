// Imports mesh geometry and mesh instances from an Assimp scene.

#include "Assimp/AssimpGeometryImporter.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <span>

namespace AssimpGeometryImporter
{
	static void PopulateVertices(const aiMesh& mesh, ImportedMeshGeometry& geometry)
	{
		geometry.vertices.resize(mesh.mNumVertices);
		for (unsigned int index = 0; index < mesh.mNumVertices; ++index)
		{
			VertexData& vertex = geometry.vertices[index];
			vertex.position = {mesh.mVertices[index].x, mesh.mVertices[index].y, mesh.mVertices[index].z};
			if (mesh.HasNormals())
			{
				vertex.normal = {mesh.mNormals[index].x, mesh.mNormals[index].y, mesh.mNormals[index].z};
			}
			if (mesh.HasTextureCoords(0))
			{
				vertex.uv = {mesh.mTextureCoords[0][index].x, mesh.mTextureCoords[0][index].y};
			}
			if (mesh.HasTangentsAndBitangents())
			{
				const aiVector3D& tangent = mesh.mTangents[index];
				const float handedness = (mesh.mNormals[index] ^ tangent) * mesh.mBitangents[index] < 0.0f ? -1.0f : 1.0f;
				vertex.tangent = {tangent.x, tangent.y, tangent.z, handedness};
			}
			if (mesh.HasVertexColors(0))
			{
				const aiColor4D& color = mesh.mColors[0][index];
				vertex.color = {color.r, color.g, color.b, color.a};
			}
		}
	}

	static ImportedMeshGeometry ExtractMeshGeometry(const aiMesh& mesh)
	{
		if (mesh.HasBones() || mesh.mNumAnimMeshes > 0)
		{
			throw Diagnostics::Error(std::format("FBX mesh '{}' contains unsupported skinning or morph targets. Use glTF for skeletal animation.", mesh.mName.C_Str()));
		}

		ImportedMeshGeometry geometry;
		PopulateVertices(mesh, geometry);
		geometry.indices.reserve(static_cast<std::size_t>(mesh.mNumFaces) * 3u);
		// Triangulation and primitive-type sorting leave only three-index faces in a triangle mesh.
		for (const aiFace& face : std::span(mesh.mFaces, mesh.mNumFaces))
		{
			geometry.indices.insert(geometry.indices.end(), face.mIndices, face.mIndices + 3);
		}
		return geometry;
	}

	static void ExtractNodeMeshes(const aiScene& scene, const aiNode& node, const aiMatrix4x4& parentTransform, std::vector<AssimpSceneNode>& nodes, ImportedScene& importedScene)
	{
		const auto sourceNodeIndex = static_cast<std::uint32_t>(nodes.size());
		const aiMatrix4x4 worldTransform = parentTransform * node.mTransformation;
		// Assimp stores column-vector matrices in row order; the engine multiplies row vectors.
		const aiMatrix4x4 engineTransform = aiMatrix4x4(worldTransform).Transpose();
		nodes.push_back({&node, DirectX::XMFLOAT4X4(&engineTransform.a1)});

		// Assimp's ValidateDataStructure checks mesh and material references, positions and face indices at admission.
		for (const unsigned int sceneMeshIndex : std::span(node.mMeshes, node.mNumMeshes))
		{
			const aiMesh& mesh = *scene.mMeshes[sceneMeshIndex];
			// Publisher-authored helper curves and points carry no triangles to rasterize.
			if ((mesh.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0)
			{
				continue;
			}

			auto primitiveIndex = importedScene.FindMeshPrimitive(sceneMeshIndex, 0);
			if (primitiveIndex == kInvalidImportedMeshPrimitiveIndex)
			{
				auto geometry = ExtractMeshGeometry(mesh);
				primitiveIndex = importedScene.AppendMeshPrimitive(std::move(geometry), sceneMeshIndex, 0);
			}
			importedScene.meshInstances.push_back(
				{
					.meshAssetIndex = primitiveIndex,
					.materialAssetIndex = scene.HasMaterials() ? mesh.mMaterialIndex : kInvalidSceneMaterialIndex,
					.sourceNodeIndex = sourceNodeIndex,
					.worldTransform = nodes[sourceNodeIndex].WorldTransform
				});
		}

		for (const aiNode* child : std::span(node.mChildren, node.mNumChildren))
		{
			ExtractNodeMeshes(scene, *child, worldTransform, nodes, importedScene);
		}
	}

	std::vector<AssimpSceneNode> ImportGeometry(const aiScene& scene, ImportedScene& importedScene)
	{
		std::vector<AssimpSceneNode> nodes;
		ExtractNodeMeshes(scene, *scene.mRootNode, aiMatrix4x4(), nodes, importedScene);
		return nodes;
	}

	std::uint32_t RequireSourceNodeIndex(std::span<const AssimpSceneNode> nodes, const aiString& name)
	{
		// The preorder matches Assimp's first-match lookup for duplicate node names.
		const auto found = std::ranges::find_if(nodes, [&name](const AssimpSceneNode& node) { return node.Node->mName == name; });
		if (found == nodes.end())
		{
			throw Diagnostics::Error(std::format("FBX attachment '{}' has no source node.", name.C_Str()));
		}
		return static_cast<std::uint32_t>(found - nodes.begin());
	}
}
