#pragma once

#include <filesystem>

// Prepares every requested texture at its output path. The caller owns publication.
void CookTextureRequestFile(const std::filesystem::path& requestFilePath);
