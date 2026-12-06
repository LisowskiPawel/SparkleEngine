#pragma once

#include <filesystem>

namespace Assets
{
	struct CookedSceneManifest;
}

namespace CookedSceneManifestWriter
{
	void Write(const Assets::CookedSceneManifest& manifest, const std::filesystem::path& outputPath);
}
