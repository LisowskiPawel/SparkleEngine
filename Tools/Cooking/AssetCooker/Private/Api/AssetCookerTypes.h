#pragma once

#include <cstdint>
#include <string>

enum class AssetCookerCategory : std::uint8_t
{
	All,
	Shaders,
	Textures,
	SceneAssets
};

struct AssetCookerDiagnosticRecord final
{
	std::string message;
	std::string sourcePath;
};
