#pragma once

#include <filesystem>
#include <string_view>

std::filesystem::path ResolveSourceTexturePath(const std::filesystem::path& sourceDirectory, std::string_view authoredPath);
