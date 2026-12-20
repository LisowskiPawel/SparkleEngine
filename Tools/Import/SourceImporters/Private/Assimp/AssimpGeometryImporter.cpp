#include "Assimp/AssimpGeometryImporter.h"
#include "Assimp/AssimpNodeTransformConverter.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <limits>
#include <span>
#include <string_view>

std::vector<AssimpSceneNode> AssimpGeometryImporter::ImportGeometry(const aiScene& scene, ImportedScene& importedScene)
{
	std::vector<AssimpSceneNode> nodes;
	nodes.reserve(scene.mNumMeshes);
	ExtractNodeMeshes(scene, *scene.mRootNode, aiMatrix4x4(), nodes, importedScene);
	return nodes;
}

std::uint32_t AssimpGeometryImporter::FindSourceNodeIndex(std::span<const AssimpSceneNode> nodes, const aiString& name) noexcept
{
	// The preorder matches Assimp's first-match lookup for duplicate node names.
	const std::string_view sourceName(name.C_Str());
	const auto found = std::ranges::find_if(nodes, [sourceName](const AssimpSceneNode& node) { return node.Node->mName.C_Str() == sourceName; });
	return found == nodes.end() ? (std::numeric_limits<std::uint32_t>::max)() : static_cast<std::uint32_t>(found - nodes.begin());
}

void AssimpGeometryImporter::ExtractNodeMeshes(const aiScene& scene, const aiNode& node, const aiMatrix4x4& parentTransform, std::vector<AssimpSceneNode>& nodes, ImportedScene& importedScene)
{
	const auto sourceNodeIndex = static_cast<std::uint32_t>(nodes.size());
	const aiMatrix4x4 worldTransform = parentTransform * node.mTransformation;
	nodes.push_back({&node, worldTransform});

	// Assimp's ValidateDataStructure checks mesh references, positions and face indices at admission.
	for (const unsigned int sceneMeshIndex : std::span(node.mMeshes, node.mNumMeshes))
	{
		AppendMeshInstance(*scene.mMeshes[sceneMeshIndex], sceneMeshIndex, sourceNodeIndex, worldTransform, importedScene);
	}

	for (unsigned int childIndex = 0; childIndex < node.mNumChildren; ++childIndex)
	{
		ExtractNodeMeshes(scene, *node.mChildren[childIndex], worldTransform, nodes, importedScene);
	}
}

void AssimpGeometryImporter::AppendMeshInstance(const aiMesh& mesh, std::uint32_t sourceMeshIndex, std::uint32_t sourceNodeIndex, const aiMatrix4x4& worldTransform, ImportedScene& importedScene)
{
	// aiProcess_SortByPType separates publisher-authored helper curves and points
	// from renderable geometry. They carry no triangles for Sparkle to rasterize,
	// so omit those meshes without weakening triangle validation below.
	if ((mesh.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0)
	{
		return;
	}

	if (mesh.HasBones())
	{
		throw Diagnostics::Error(std::format("FBX mesh '{}' contains unsupported skinning. Use glTF for skeletal animation.", GetMeshName(mesh)));
	}

	ImportedMeshPrimitiveIndex importedPrimitiveIndex = importedScene.FindMeshPrimitive(sourceMeshIndex, 0);
	if (importedPrimitiveIndex == kInvalidImportedMeshPrimitiveIndex)
	{
		ImportedMeshGeometry meshGeometry = ExtractMeshGeometry(mesh);

		ImportedMeshPrimitive primitiveEntry;
		primitiveEntry.geometry = std::move(meshGeometry);
		primitiveEntry.sourceMeshIndex = sourceMeshIndex;
		primitiveEntry.sourceMeshName = mesh.mName.C_Str();
		importedPrimitiveIndex = static_cast<ImportedMeshPrimitiveIndex>(importedScene.meshPrimitives.size());
		importedScene.meshPrimitives.push_back(std::move(primitiveEntry));
	}

	ImportedMeshInstance instanceEntry;
	instanceEntry.primitiveIndex = importedPrimitiveIndex;
	instanceEntry.worldTransform = AssimpNodeTransformConverter::ConvertAssimpTransformToEngine(worldTransform);
	instanceEntry.materialIndex = ResolveMaterialIndex(mesh, importedScene);
	instanceEntry.sourceNodeIndex = sourceNodeIndex;
	importedScene.meshInstances.push_back(std::move(instanceEntry));
}

ImportedMeshGeometry AssimpGeometryImporter::ExtractMeshGeometry(const aiMesh& mesh)
{
	if (mesh.mNumAnimMeshes > 0)
	{
		throw Diagnostics::Error(std::format("Assimp mesh '{}' contains unsupported morph targets.", GetMeshName(mesh)));
	}

	ImportedMeshGeometry meshGeometry;
	meshGeometry.indices.reserve(static_cast<std::size_t>(mesh.mNumFaces) * 3u);
	meshGeometry.vertices.resize(mesh.mNumVertices);
	PopulateVertices(mesh, meshGeometry);
	AppendTriangleIndices(mesh, meshGeometry);

	return meshGeometry;
}

void AssimpGeometryImporter::PopulateVertices(const aiMesh& mesh, ImportedMeshGeometry& meshGeometry)
{
	for (unsigned int vertexIndex = 0; vertexIndex < mesh.mNumVertices; ++vertexIndex)
	{
		VertexData& vertex = meshGeometry.vertices[vertexIndex];
		vertex.position = DirectX::XMFLOAT3(mesh.mVertices[vertexIndex].x, mesh.mVertices[vertexIndex].y, mesh.mVertices[vertexIndex].z);

		if (mesh.HasNormals())
		{
			vertex.normal = DirectX::XMFLOAT3(mesh.mNormals[vertexIndex].x, mesh.mNormals[vertexIndex].y, mesh.mNormals[vertexIndex].z);
		}

		if (mesh.HasTextureCoords(0))
		{
			vertex.uv = DirectX::XMFLOAT2(mesh.mTextureCoords[0][vertexIndex].x, mesh.mTextureCoords[0][vertexIndex].y);
		}

		if (mesh.HasTangentsAndBitangents())
		{
			const aiVector3D& normal = mesh.mNormals[vertexIndex];
			const aiVector3D& tangent = mesh.mTangents[vertexIndex];
			const aiVector3D& bitangent = mesh.mBitangents[vertexIndex];
			const float handedness = (normal ^ tangent) * bitangent < 0.0f ? -1.0f : 1.0f;
			vertex.tangent = DirectX::XMFLOAT4(tangent.x, tangent.y, tangent.z, handedness);
		}

		if (mesh.HasVertexColors(0))
		{
			vertex.color = DirectX::XMFLOAT4(mesh.mColors[0][vertexIndex].r, mesh.mColors[0][vertexIndex].g, mesh.mColors[0][vertexIndex].b, mesh.mColors[0][vertexIndex].a);
		}
	}
}

void AssimpGeometryImporter::AppendTriangleIndices(const aiMesh& mesh, ImportedMeshGeometry& meshGeometry)
{
	for (unsigned int faceIndex = 0; faceIndex < mesh.mNumFaces; ++faceIndex)
	{
		const aiFace& face = mesh.mFaces[faceIndex];
		if (face.mNumIndices != 3)
		{
			throw Diagnostics::Error(std::format("Assimp face {} in mesh '{}' is not a triangle.", faceIndex, GetMeshName(mesh)));
		}
		meshGeometry.indices.insert(meshGeometry.indices.end(), face.mIndices, face.mIndices + face.mNumIndices);
	}
}

ImportedMaterialIndex AssimpGeometryImporter::ResolveMaterialIndex(const aiMesh& mesh, const ImportedScene& importedScene)
{
	if (importedScene.materials.empty())
	{
		return kInvalidImportedMaterialIndex;
	}

	if (mesh.mMaterialIndex < importedScene.materials.size())
	{
		return static_cast<ImportedMaterialIndex>(mesh.mMaterialIndex);
	}

	throw Diagnostics::Error(std::format("Assimp mesh '{}' references unknown material index {}.", GetMeshName(mesh), mesh.mMaterialIndex));
}

const char* AssimpGeometryImporter::GetMeshName(const aiMesh& mesh) noexcept
{
	return mesh.mName.length > 0 ? mesh.mName.C_Str() : "<unnamed-mesh>";
}
