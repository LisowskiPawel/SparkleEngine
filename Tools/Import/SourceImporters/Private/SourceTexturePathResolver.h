// Resolves the texture path a source material authored to the file it names.

#pragma once

#include <filesystem>
#include <string_view>

// The authored path is UTF-8. Resolving fails when the file does not exist.
std::filesystem::path ResolveSourceTexturePath(const std::filesystem::path& sourceDirectory, std::string_view authoredPath);
