#include "Fbx/FbxImporter.h"

#include "Assimp/AssimpGeometryImporter.h"
#include "Assimp/AssimpMaterialImporter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Fbx/FbxSceneAttachments.h"

#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/postprocess.h>

#include <cmath>
#include <format>

ImportedScene ImportFbxScene(const std::filesystem::path& filePath)
{
	Assimp::Importer importer;
	importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);
	importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_ANIMATIONS, false);
	constexpr unsigned int importFlags = aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace | aiProcess_SortByPType | aiProcess_ValidateDataStructure
		| aiProcess_ImproveCacheLocality | aiProcess_GlobalScale | aiProcess_ConvertToLeftHanded;
	const aiScene* scene = importer.ReadFile(filePath.string(), importFlags);
	if (!scene || !scene->mRootNode)
	{
		throw Diagnostics::Error(std::format("Cannot parse Assimp source '{}' ({}).", filePath.string(), importer.GetErrorString()));
	}
	// The admitted FBX reader opens this file. Material texture paths are observed by the cooker.
	ImportedScene importedScene;
	importedScene.sourceFiles.push_back({filePath, true});
	if (scene->mNumTextures != 0)
	{
		throw Diagnostics::Error(std::format("FBX source '{}' contains embedded textures. Export the images as external files and update the material references.", filePath.string()));
	}

	const float sourceMetersPerUnit = importer.GetPropertyFloat(AI_CONFIG_APP_SCALE_KEY, 0.0f);
	if (!std::isfinite(sourceMetersPerUnit) || sourceMetersPerUnit <= 0.0f)
	{
		throw Diagnostics::Error("FBX source does not provide a valid linear-unit conversion to metres.");
	}

	AssimpMaterialImporter::ImportMaterials(*scene, filePath.parent_path(), importedScene);
	const auto nodes = AssimpGeometryImporter::ImportGeometry(*scene, importedScene);
	ImportFbxSceneAttachments(*scene, nodes, sourceMetersPerUnit, importedScene);
	return importedScene;
}
