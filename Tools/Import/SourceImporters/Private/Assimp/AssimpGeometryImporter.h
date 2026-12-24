#pragma once

#include "SourceImporters/Public/Types/ImportedScene.h"

#include <assimp/scene.h>

#include <span>

struct AssimpSceneNode final
{
	const aiNode* Node;
	DirectX::XMFLOAT4X4 WorldTransform;
};

namespace AssimpGeometryImporter
{
	std::vector<AssimpSceneNode> ImportGeometry(const aiScene& scene, ImportedScene& importedScene);
	std::uint32_t RequireSourceNodeIndex(std::span<const AssimpSceneNode> nodes, const aiString& name);
}
