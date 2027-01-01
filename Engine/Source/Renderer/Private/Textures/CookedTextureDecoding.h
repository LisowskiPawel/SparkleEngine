// Turns a cooked texture file into pixels ready for upload and rejects malformed files.

#pragma once

#include "RHI/Public/Resources/RhiStagingUploader.h"

#include <cstdint>
#include <filesystem>
#include <vector>

// Refuses a file larger than the caller has set memory aside for.
std::vector<std::uint8_t> ReadCookedTextureFile(const std::filesystem::path& path, std::uint64_t maximumBytes);
RhiTextureUploadDesc DecodeCookedTexture(const std::filesystem::path& path, std::vector<std::uint8_t> bytes);
