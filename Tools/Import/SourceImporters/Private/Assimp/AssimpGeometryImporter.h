#pragma once

#include "Types/ImportedScene.h"

#include <assimp/scene.h>

#include <span>

struct AssimpSceneNode final
{
	const aiNode* Node;
	aiMatrix4x4 WorldTransform;
};

class AssimpGeometryImporter final
{
public:
	static std::vector<AssimpSceneNode> ImportGeometry(const aiScene& scene, ImportedScene& importedScene);
	static std::uint32_t FindSourceNodeIndex(std::span<const AssimpSceneNode> nodes, const aiString& name) noexcept;

private:
	static void ExtractNodeMeshes(const aiScene& scene, const aiNode& node, const aiMatrix4x4& parentTransform, std::vector<AssimpSceneNode>& nodes, ImportedScene& importedScene);
	static void AppendMeshInstance(const aiMesh& mesh, std::uint32_t sourceMeshIndex, std::uint32_t sourceNodeIndex, const aiMatrix4x4& worldTransform, ImportedScene& importedScene);
	static ImportedMeshGeometry ExtractMeshGeometry(const aiMesh& mesh);
	static void PopulateVertices(const aiMesh& mesh, ImportedMeshGeometry& meshGeometry);
	static void AppendTriangleIndices(const aiMesh& mesh, ImportedMeshGeometry& meshGeometry);
	static ImportedMaterialIndex ResolveMaterialIndex(const aiMesh& mesh, const ImportedScene& importedScene);
	static const char* GetMeshName(const aiMesh& mesh) noexcept;
};
