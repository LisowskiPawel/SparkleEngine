// Resolves external images and makes embedded image bytes available to the file-based cooker.

#pragma once

#include <filesystem>
#include <string_view>

// The authored path is UTF-8. Resolving fails when the file does not exist.
std::filesystem::path ResolveSourceTexturePath(const std::filesystem::path& sourceDirectory, std::string_view authoredPath);

std::filesystem::path ExtractEmbeddedImage(std::string_view bytes, std::string_view extension);
