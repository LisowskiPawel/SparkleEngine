// Imports an FBX or OBJ source scene; each stage reads one part of the parsed file into the imported scene.

#pragma once

#include "SourceImporters/Public/ImportedScene.h"
#include "SceneRecipe/Public/SceneImportSettings.h"

#include <span>

struct aiNode;
struct aiScene;

// The source hierarchy in the order geometry import visits it; an attachment finds its node here.
struct AssimpSceneNode final
{
	const aiNode* Node;
	DirectX::XMFLOAT4X4 WorldTransform;
};

ImportedScene ImportAssimpScene(const std::filesystem::path& filePath, const SceneImportSettings& settings);

void ImportAssimpMaterials(const aiScene& scene, const std::filesystem::path& sourceDirectory, bool bSpecularTextureIsOrm, ImportedScene& importedScene);
std::vector<AssimpSceneNode> ImportAssimpGeometry(const aiScene& scene, bool bNormalMapYDown, ImportedScene& importedScene);
void ImportAssimpSceneAttachments(const aiScene& source, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& scene);
