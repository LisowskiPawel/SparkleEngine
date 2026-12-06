#include "CookImportedScene.h"

#include "CookedMeshAssetBuilder.h"
#include "CookedSceneBuild.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "MaterialCooker.h"
#include "SceneCooker.h"
#include "SourceSceneImporter.h"

#include <string>

void RethrowScenePreparationFailure(const std::exception_ptr& failure, const std::filesystem::path& sourcePath)
{
	try
	{
		std::rethrow_exception(failure);
	}
	catch (const std::exception& error)
	{
		const auto source = Strings::ToNarrow(sourcePath.wstring());
		const std::string_view reason(error.what());
		if (reason.find(source) != std::string_view::npos)
		{
			throw;
		}
		throw Diagnostics::Error(std::string(reason) + " source='" + source + "'");
	}
	catch (...)
	{
		throw Diagnostics::Error("Unknown scene preparation failure for '" + Strings::ToNarrow(sourcePath.wstring()) + "'.");
	}
}

CookedSceneBuild CookImportedScene(ImportedScene& importedScene, std::string_view sourceId)
{
	CookedSceneBuild build;
	build.outputs.meshAssets = CookedMeshAssetBuilder::BuildMeshAssets(importedScene.meshPrimitives, sourceId);
	build.outputs.materialAssets = MaterialCooker::BuildMaterialAssets(importedScene.materials, sourceId);
	SceneCooker::BuildManifest(importedScene, sourceId, build);
	return build;
}
