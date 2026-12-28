// Cooks the textures of one cook run, reusing every texture whose source, policy and cooked file are unchanged.

#include "AssetCookStages.h"
#include "CookRecord.h"

#include "CookTaskRange/Public/CookTaskRange.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Hash/FnvHash.h"
#include "ToolSupport/Public/ToolConsole.h"
#include "SourceImporters/Public/SourceSceneImporter.h"

#include <format>

struct StaleTexture final
{
	const TextureCookRequest& request;
	std::filesystem::path recordPath;
	CookRecord record;
	SparkleTools::StagedFile file;
};

// The name holds only a hash, because the cache lies deep enough to push a repeated texture path over the Windows path limit.
static std::filesystem::path BuildRecordPath(const TextureCookRequest& request, const std::filesystem::path& cache)
{
	const std::string policy = DescribeTextureCookPolicy(request.policy);
	const std::string identity = std::format("{}|{}|{}", policy, request.sourcePath.generic_string(), request.outputPath.generic_string());
	const std::string hash = Formatting::FormatHexUInt64(Hash::Fnv1a64(identity));
	return cache / "Textures" / (hash + ".json");
}

static std::vector<StaleTexture> FindStaleTextures(std::span<const TextureCookRequest> requests, const std::filesystem::path& cache)
{
	const CookRecord tools = StartCookRecord();
	std::vector<StaleTexture> stale;
	for (const TextureCookRequest& request : requests)
	{
		std::filesystem::path recordPath = BuildRecordPath(request, cache);
		if (!IsCookCurrent(recordPath))
		{
			StaleTexture& texture = stale.emplace_back(request, std::move(recordPath), tools);
			// Before the first texture is cooked, so a missing source ends the run at once.
			if (request.sourcePath.parent_path() == EmbeddedImageDirectory())
			{
				RecordCookProduct(texture.record, {.StagedPath = request.sourcePath, .FinalPath = request.sourcePath});
			}
			else
			{
				RecordCookSource(texture.record, request.sourcePath);
			}
		}
	}
	return stale;
}

void CookTextures(const ShowcaseCookPlan& plan, const std::filesystem::path& cache)
{
	const std::vector<TextureCookRequest> requests = CollectTextureCookRequests(plan, cache);
	std::vector<std::filesystem::path> directories;
	for (const TextureCookRequest& request : requests)
	{
		directories.push_back(request.outputPath.parent_path());
	}
	SparkleTools::StagedFileSet files(directories);

	std::vector<StaleTexture> stale = FindStaleTextures(requests, cache);
	ToolConsole::Progress(std::format("Textures to cook: {} of {} requested.", stale.size(), requests.size()));
	for (StaleTexture& texture : stale)
	{
		texture.file = files.StageFile(texture.request.outputPath);
	}
	RunCookRange(
		"Textures",
		stale.size(),
		[&](std::size_t index)
		{
			StaleTexture& texture = stale[index];
			CookTexture(texture.request, texture.file.StagedPath);
			RecordCookProduct(texture.record, texture.file);
		},
		[&](std::size_t index) -> std::filesystem::path { return stale[index].request.sourcePath; });

	files.Commit();
	for (const StaleTexture& texture : stale)
	{
		WriteCookRecord(texture.recordPath, texture.record);
	}
}
