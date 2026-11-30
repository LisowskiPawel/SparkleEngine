#include "CookImportedScene.h"

#include "CookedMeshAssetBuilder.h"
#include "MaterialCooker.h"
#include "SceneCooker.h"
#include "SourceSceneImporter.h"

CookedSceneBuild CookImportedScene(const std::filesystem::path& sourcePath, std::string_view sourceId)
{
	const SourceImportOutput importOutput = ImportSourceScene(sourcePath);
	CookedSceneBuild build;
	build.outputs.meshAssets = CookedMeshAssetBuilder::BuildMeshAssets(importOutput, sourceId);
	build.outputs.materialAssets = MaterialCooker::BuildMaterialAssets(importOutput, sourceId);
	SceneCooker::BuildManifest(importOutput, sourceId, build);
	return build;
}
