#pragma once

#include <filesystem>

struct ShaderCookResult final
{
	std::filesystem::path debugManifestPath;
	bool bHasCookedShaders = false;
};
