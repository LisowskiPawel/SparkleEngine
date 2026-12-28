// Cooks the textures of one cook run, reusing every texture whose source, policy and cooked file are unchanged.

#include "AssetCookStages.h"
#include "CookRecord.h"

#include "CookExecution/Public/CookTaskRange.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Hash/FnvHash.h"
#include "CookExecution/Public/CookConsole.h"
#include "SourceImporters/Public/SourceSceneImporter.h"

#include <format>

struct StaleTexture final
{
	const TextureCookRequest& Request;
	std::filesystem::path RecordPath;
	CookRecord Record;
	SparkleTools::StagedFile File;
};

// The name holds only a hash, because the cache lies deep enough to push a repeated texture path over the Windows path limit.
static std::filesystem::path BuildRecordPath(const TextureCookRequest& request, const std::filesystem::path& cache)
{
	const std::string policy = DescribeTextureCookPolicy(request.Policy);
	const auto sourcePathText = request.SourcePath.generic_string();
	const auto outputPathText = request.OutputPath.generic_string();
	const std::string identity = std::format("{}|{}|{}", policy, sourcePathText, outputPathText);

	const auto identityHash = Hash::Fnv1a64(identity);
	const std::string hash = Formatting::FormatHexUInt64(identityHash);
	const auto recordPath = cache / "Textures" / (hash + ".json");
	return recordPath;
}

static std::vector<StaleTexture> FindStaleTextures(std::span<const TextureCookRequest> requests, const std::filesystem::path& cache)
{
	const CookRecord tools = StartCookRecord();
	std::vector<StaleTexture> stale;
	for (const TextureCookRequest& request : requests)
	{
		std::filesystem::path recordPath = BuildRecordPath(request, cache);
		const bool bIsCookCurrent = IsCookCurrent(recordPath);
		if (!bIsCookCurrent)
		{
			StaleTexture& texture = stale.emplace_back(request, std::move(recordPath), tools);

			// Before the first texture is cooked, so a missing source ends the run at once.
			const bool bIsEmbeddedImage = IsEmbeddedImage(request.SourcePath);
			if (bIsEmbeddedImage)
			{
				RecordCookProduct(texture.Record, {.StagedPath = request.SourcePath, .FinalPath = request.SourcePath});
			}
			else
			{
				RecordCookSource(texture.Record, request.SourcePath);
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
		directories.push_back(request.OutputPath.parent_path());
	}

	SparkleTools::StagedFileSet files(directories);

	std::vector<StaleTexture> stale = FindStaleTextures(requests, cache);
	const auto staleCount = stale.size();
	const auto requestCount = requests.size();
	const std::string progressMessage = std::format("Textures to cook: {} of {} requested.", staleCount, requestCount);
	CookConsole::Progress(progressMessage);

	for (StaleTexture& texture : stale)
	{
		texture.File = files.StageFile(texture.Request.OutputPath);
	}

	RunCookRange(
		"Textures",
		stale.size(),
		[&](std::size_t index)
		{
			StaleTexture& texture = stale[index];
			CookTexture(texture.Request, texture.File.StagedPath);
			RecordCookProduct(texture.Record, texture.File);
		},
		[&](std::size_t index) -> std::filesystem::path { return stale[index].Request.SourcePath; });

	files.Commit();

	for (const StaleTexture& texture : stale)
	{
		WriteCookRecord(texture.RecordPath, texture.Record);
	}
}
