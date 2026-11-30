#pragma once

#include <span>

struct CookedSceneBuild;
struct PreparedSceneManifest;

class CookedSceneGenerationWriter final
{
public:
	static void Publish(std::span<const CookedSceneBuild* const> builds, std::span<const PreparedSceneManifest> manifests);
};
