#pragma once

#include <string_view>

struct CookedSceneBuild;
struct CookedSceneManifestBuildData;
struct SourceImportOutput;

namespace SceneCooker
{
	void BuildManifest(const SourceImportOutput& importOutput, std::string_view sourceId, CookedSceneBuild& outBuild);
	void AppendSceneManifest(const CookedSceneManifestBuildData& source, CookedSceneManifestBuildData& product);
}
