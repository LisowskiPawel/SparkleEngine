#include "PCH.h"

#include "Fbx/FbxImporter.h"

#include "Assimp/AssimpGeometryImporter.h"
#include "Assimp/AssimpMaterialImporter.h"
#include "Assimp/AssimpSceneReader.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Fbx/FbxCameraImporter.h"
#include "Fbx/FbxLightImporter.h"

#include <assimp/Importer.hpp>
#include <assimp/config.h>

#include <cmath>
#include <format>

static float ReadSourceMetersPerUnit(const Assimp::Importer& importer)
{
	const float metersPerSourceUnit = importer.GetPropertyFloat(AI_CONFIG_APP_SCALE_KEY, 0.0f);
	if (!std::isfinite(metersPerSourceUnit) || metersPerSourceUnit <= 0.0f)
	{
		throw Diagnostics::Error("FBX source does not provide a valid linear-unit conversion to metres.");
	}

	return metersPerSourceUnit;
}

ImportedScene ImportFbxScene(const std::filesystem::path& filePath)
{
	ImportedScene importedScene;

	Assimp::Importer importer;
	importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);
	importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_ANIMATIONS, false);
	const aiScene& scene = AssimpSceneReader::LoadScene(filePath, importer, importedScene.sourceFiles);
	if (scene.mNumTextures != 0)
	{
		throw Diagnostics::Error(std::format("FBX source '{}' contains embedded textures. Export the images as external files and update the material references.", filePath.string()));
	}

	const float sourceMetersPerUnit = ReadSourceMetersPerUnit(importer);
	importedScene.materials.reserve(scene.mNumMaterials);
	const std::size_t importedMeshInstanceCount = AssimpGeometryImporter::CountImportedMeshInstances(*scene.mRootNode);
	importedScene.meshPrimitives.reserve(scene.mNumMeshes);
	importedScene.meshInstances.reserve(importedMeshInstanceCount);

	AssimpMaterialImporter::ImportMaterials(scene, filePath.parent_path(), importedScene);

	AssimpGeometryImporter::ImportGeometry(scene, importedScene);
	FbxCameraImporter::ImportCameras(scene, sourceMetersPerUnit, importedScene);
	FbxLightImporter::ImportLights(scene, sourceMetersPerUnit, importedScene);

	return importedScene;
}
