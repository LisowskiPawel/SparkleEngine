#pragma once

#include "Types/ImportedScene.h"

#include <assimp/scene.h>

#include <span>

class FbxCameraImporter final
{
public:
	static void ImportCameras(const aiScene& scene, std::span<const aiNode* const> nodes, float sourceMetersPerUnit, ImportedScene& importedScene);

private:
	static float ResolveFovYRadians(const aiCamera& camera) noexcept;
};
