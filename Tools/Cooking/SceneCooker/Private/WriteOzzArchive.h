// Writes the skeleton and animation assets of a cooked scene.

#pragma once

#include <filesystem>

struct CookedAnimationAssetBuild;
struct CookedSkeletonAssetBuild;

void WriteCookedAnimation(const CookedAnimationAssetBuild& asset, const std::filesystem::path& outputPath);
void WriteCookedSkeleton(const CookedSkeletonAssetBuild& asset, const std::filesystem::path& outputPath);
