#pragma once

#include "Types/ImportedScene.h"

#include <assimp/scene.h>

#include <span>

class FbxLightImporter final
{
public:
	static void ImportLights(const aiScene& scene, std::span<const aiNode* const> nodes, float sourceMetersPerUnit, ImportedScene& importedScene);
};
