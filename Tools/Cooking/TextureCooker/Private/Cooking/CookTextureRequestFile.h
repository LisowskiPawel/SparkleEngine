#pragma once

#include <filesystem>

// Prepares every requested texture in a new directory. The caller owns publication.
void CookTextureRequestFile(const std::filesystem::path& requestFilePath, const std::filesystem::path& preparedDirectory);
