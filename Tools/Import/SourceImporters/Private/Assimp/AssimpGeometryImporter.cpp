// Imports mesh geometry and mesh instances from an Assimp scene.

#include "Assimp/AssimpImporter.h"

#include "Core/Public/Diagnostics/Error.h"

#include <assimp/scene.h>

#include <format>
#include <span>
#include <utility>

static void PopulateVertices(const aiMesh& mesh, bool bNormalMapYDown, MeshData& geometry)
{
	geometry.Vertices.resize(mesh.mNumVertices);
	for (unsigned int index = 0; index < mesh.mNumVertices; ++index)
	{
		VertexData& vertex = geometry.Vertices[index];
		vertex.ObjectPosition = {mesh.mVertices[index].x, mesh.mVertices[index].y, mesh.mVertices[index].z};
		vertex.ObjectVertexNormal = {mesh.mNormals[index].x, mesh.mNormals[index].y, mesh.mNormals[index].z};

		const bool bHasTextureCoords = mesh.HasTextureCoords(0);
		if (bHasTextureCoords)
		{
			vertex.Uv = {mesh.mTextureCoords[0][index].x, mesh.mTextureCoords[0][index].y};
		}

		const bool bHasTangentsAndBitangents = mesh.HasTangentsAndBitangents();
		if (bHasTangentsAndBitangents)
		{
			const aiVector3D& tangent = mesh.mTangents[index];
			const float handedness = (mesh.mNormals[index] ^ tangent) * mesh.mBitangents[index] < 0.0f ? -1.0f : 1.0f;
			vertex.ObjectTangent = {tangent.x, tangent.y, tangent.z, bNormalMapYDown ? -handedness : handedness};
		}

		const bool bHasVertexColors = mesh.HasVertexColors(0);
		if (bHasVertexColors)
		{
			const aiColor4D& color = mesh.mColors[0][index];
			vertex.Color = {color.r, color.g, color.b, color.a};
		}
	}
}

static MeshData ExtractMeshGeometry(const aiMesh& mesh, const ImportedMaterial* material, bool bNormalMapYDown)
{
	const bool bAnimatedMesh = mesh.HasBones() || mesh.mNumAnimMeshes > 0;
	if (bAnimatedMesh)
	{
		const char* sourceName = mesh.mName.C_Str();
		const std::string message = std::format("Assimp mesh '{}' contains unsupported skinning or morph targets. Use glTF for skeletal animation.", sourceName);
		throw Diagnostics::Error(message);
	}

	const bool bMissingNormals = !mesh.HasNormals();
	if (bMissingNormals)
	{
		const char* sourceName = mesh.mName.C_Str();
		const std::string message = std::format("Assimp mesh '{}' has no authored normals.", sourceName);
		throw Diagnostics::Error(message);
	}

	const bool bNormalMapped = material && material->FindTexture(TextureGroup::NormalMap);
	const bool bMissingTangentFrame = !mesh.HasTextureCoords(0) || !mesh.HasTangentsAndBitangents();
	const bool bMissingAttributes = bNormalMapped && bMissingTangentFrame;
	if (bMissingAttributes)
	{
		const char* sourceName = mesh.mName.C_Str();
		const std::string message = std::format("Assimp mesh '{}' requires UVs and a tangent frame for its normal map.", sourceName);
		throw Diagnostics::Error(message);
	}

	MeshData geometry;
	PopulateVertices(mesh, bNormalMapped && bNormalMapYDown, geometry);

	geometry.Indices.reserve(static_cast<std::size_t>(mesh.mNumFaces) * 3u);
	for (const aiFace& face : std::span(mesh.mFaces, mesh.mNumFaces))
	{
		const bool bNonTriangularFace = face.mNumIndices != 3;
		if (bNonTriangularFace)
		{
			const char* sourceName = mesh.mName.C_Str();
			const std::string message = std::format("Assimp mesh '{}' contains a face with {} indices.", sourceName, face.mNumIndices);
			throw Diagnostics::Error(message);
		}

		geometry.Indices.insert(geometry.Indices.end(), face.mIndices, face.mIndices + 3);
	}

	return geometry;
}

static void CollectSceneNodes(const aiNode& node, const aiMatrix4x4& parentTransform, std::vector<AssimpSceneNode>& nodes)
{
	const aiMatrix4x4 worldTransform = parentTransform * node.mTransformation;

	// Assimp stores column-vector matrices in row order. The engine multiplies row vectors.
	const aiMatrix4x4 engineTransform = aiMatrix4x4(worldTransform).Transpose();
	nodes.push_back({&node, DirectX::XMFLOAT4X4(&engineTransform.a1)});
	for (const aiNode* child : std::span(node.mChildren, node.mNumChildren))
	{
		CollectSceneNodes(*child, worldTransform, nodes);
	}
}

static void ExtractNodeMeshes(const aiScene& scene, const AssimpSceneNode& source, std::uint32_t sourceNodeIndex, bool bNormalMapYDown, ImportedScene& importedScene)
{
	// Assimp's ValidateDataStructure checks mesh and material references, positions and face indices at admission.
	for (const unsigned int sceneMeshIndex : std::span(source.Node->mMeshes, source.Node->mNumMeshes))
	{
		const aiMesh& mesh = *scene.mMeshes[sceneMeshIndex];

		// Publisher-authored helper curves and points carry no triangles to rasterize.
		const bool bNoFaces = (mesh.mPrimitiveTypes & (aiPrimitiveType_TRIANGLE | aiPrimitiveType_POLYGON)) == 0;
		if (bNoFaces)
		{
			continue;
		}

		std::optional<std::uint32_t> primitiveIndex = importedScene.FindMeshPrimitive(sceneMeshIndex, 0);
		const bool bMissingPrimitive = !primitiveIndex;
		if (bMissingPrimitive)
		{
			const auto* material = scene.HasMaterials() ? &importedScene.Materials.at(mesh.mMaterialIndex) : nullptr;
			MeshData geometry = ExtractMeshGeometry(mesh, material, bNormalMapYDown);
			primitiveIndex = importedScene.AppendMeshPrimitive({.Geometry = std::move(geometry), .SourceMeshIndex = sceneMeshIndex});
		}

		importedScene.MeshInstances.push_back(
			{.MeshAssetIndex = *primitiveIndex,
				.MaterialAssetIndex = scene.HasMaterials() ? mesh.mMaterialIndex : kInvalidSceneMaterialIndex,
				.SourceNodeIndex = sourceNodeIndex,
				.WorldTransform = source.WorldTransform});
	}
}

std::vector<AssimpSceneNode> ImportAssimpGeometry(const aiScene& scene, bool bNormalMapYDown, ImportedScene& importedScene)
{
	std::vector<AssimpSceneNode> nodes;
	CollectSceneNodes(*scene.mRootNode, aiMatrix4x4(), nodes);
	for (std::size_t index = 0; index < nodes.size(); ++index)
	{
		ExtractNodeMeshes(scene, nodes[index], static_cast<std::uint32_t>(index), bNormalMapYDown, importedScene);
	}
	return nodes;
}
