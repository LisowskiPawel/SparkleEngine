// Answers whether the cooked content a level needs is present and usable, without loading it.

#pragma once

#include <filesystem>
#include <string_view>

struct ProjectLevelCatalogEntry;

bool HasPreparedSharedContent(const std::filesystem::path& cooked, std::string_view graphicsApi);
bool HasPreparedLevelScene(const std::filesystem::path& cooked, const ProjectLevelCatalogEntry& level);
