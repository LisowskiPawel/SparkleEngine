#include "CookImportedScene.h"

#include "CookedMeshAssetBuilder.h"
#include "CookedSceneBuild.h"
#include "MaterialCooker.h"
#include "SceneCooker.h"
#include "SourceSceneImporter.h"

#include <utility>

CookedSceneBuild CookImportedScene(ImportedScene& importedScene, std::string_view sourceId)
{
	CookedSceneBuild build;
	build.outputs.meshAssets = CookedMeshAssetBuilder::BuildMeshAssets(importedScene.meshPrimitives, sourceId);
	build.outputs.materialAssets = MaterialCooker::BuildMaterialAssets(importedScene.materials, sourceId);
	SceneCooker::BuildManifest(std::move(importedScene), sourceId, build);
	return build;
}
