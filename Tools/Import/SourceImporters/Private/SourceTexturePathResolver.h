// Resolves the texture path a source material authored to the file it names.

#pragma once

#include <filesystem>
#include <optional>
#include <string_view>

// The authored path is UTF-8. Resolving fails when the file does not exist.
std::optional<std::filesystem::path> FindSourceTexture(const std::filesystem::path& sourceDirectory, std::string_view authoredPath);
std::filesystem::path ResolveSourceTexturePath(const std::filesystem::path& sourceDirectory, std::string_view authoredPath);
