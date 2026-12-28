// Prepares a level for cooking: downloads the asset pack it still needs and selects it.

#pragma once

#include <filesystem>
#include <stop_token>
#include <string>

inline constexpr const char* kAssetSyncScript = "Tools/Launcher/SparkleLauncher/Scripts/SyncAssetPack.cmake";

void SyncLevel(const std::filesystem::path& workspace, const std::string& levelId, std::stop_token stop);
