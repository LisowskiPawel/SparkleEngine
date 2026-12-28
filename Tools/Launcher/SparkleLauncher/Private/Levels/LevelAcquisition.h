// Installs or repairs a single Showcase level.

#pragma once

#include <filesystem>
#include <stop_token>
#include <string>

bool CanSyncLevels(const std::filesystem::path& workspace);
void SyncLevel(const std::filesystem::path& workspace, const std::string& levelId, std::stop_token stop, const std::string& localUrl = {});
