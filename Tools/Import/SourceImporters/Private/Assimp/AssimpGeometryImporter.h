#pragma once

#include "Types/ImportedScene.h"

#include <assimp/scene.h>

class AssimpGeometryImporter final
{
public:
	static std::size_t CountImportedMeshInstances(const aiNode& node) noexcept;
	static void ImportGeometry(const aiScene& scene, ImportedScene& importedScene);

private:
	static void ExtractNodeMeshes(const aiScene& scene, const aiNode& node, const aiMatrix4x4& parentTransform, std::uint32_t& nextNodeIndex, ImportedScene& importedScene);
	static void AppendMeshInstance(const aiMesh& mesh, std::uint32_t sourceMeshIndex, std::uint32_t sourceNodeIndex, const aiMatrix4x4& worldTransform, ImportedScene& importedScene);
	static ImportedMeshGeometry ExtractMeshGeometry(const aiMesh& mesh);
	static void PopulateVertices(const aiMesh& mesh, ImportedMeshGeometry& meshGeometry);
	static void AppendTriangleIndices(const aiMesh& mesh, ImportedMeshGeometry& meshGeometry);
	static ImportedMaterialIndex ResolveMaterialIndex(const aiMesh& mesh, const ImportedScene& importedScene);
	static const char* GetMeshName(const aiMesh& mesh) noexcept;
};
