#include "BuildTextureCookRequests.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "MaterialCooker.h"
#include "SourceSceneImporter.h"
#include "TextureCookRequestList.h"
#include "Cooking/DefaultTextureCookRequestBuilder.h"

#include <utility>

static void AppendProjectTextureCookRequests(const std::filesystem::path& projectRoot, TextureCookRequestSet& requests)
{
	const auto requestPath = projectRoot / "TextureCookRequests.txt";
	if (!std::filesystem::exists(requestPath))
	{
		return;
	}

	const auto& cookedRoot = Filesystem::GetCookedTextureRootPath();
	for (TextureCookRequest& request : LoadTextureCookRequestList(requestPath))
	{
		request.sourcePath = projectRoot / request.sourcePath;
		request.outputPath = cookedRoot / request.outputPath;
		if (!Paths::IsUnderRoot(request.sourcePath, projectRoot) || !Paths::IsUnderRoot(request.outputPath, cookedRoot))
		{
			throw Diagnostics::Error("Texture request paths must stay under the project and cooked texture roots: " + requestPath.string());
		}
		requests.Add(request);
	}
}

bool BuildTextureCookRequests(const AssetCookerProjectCookPlan& plan, AssetCookerDiagnostics& diagnostics, const std::filesystem::path& outputPath)
{
	TextureCookRequestSet requestSet;
	bool bSceneRequestsFailed = false;
	for (const AssetCookerSceneEntry& sceneEntry : plan.sceneEntries)
	{
		try
		{
			const SourceImportOutput importOutput = ImportSourceScene(sceneEntry.sourcePath);
			MaterialCooker::AppendTextureCookRequests(importOutput, requestSet);
		}
		catch (const Diagnostics::Error& error)
		{
			diagnostics.AddError(error.what(), sceneEntry.sourcePath);
			bSceneRequestsFailed = true;
		}
	}

	if (bSceneRequestsFailed)
	{
		return false;
	}

	try
	{
		AppendDefaultTextureCookRequests(requestSet);
		AppendProjectTextureCookRequests(plan.projectRoot, requestSet);
	}
	catch (const Diagnostics::Error& error)
	{
		diagnostics.AddError(error.what());
		return false;
	}

	try
	{
		WriteTextureCookRequestList(outputPath, std::move(requestSet));
	}
	catch (const Diagnostics::Error& error)
	{
		diagnostics.AddError(error.what(), outputPath);
		return false;
	}

	return true;
}
