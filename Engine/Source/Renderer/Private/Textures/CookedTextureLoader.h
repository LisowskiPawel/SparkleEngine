// Turns a cooked texture file into pixels ready for upload and rejects malformed files.

#pragma once

#include "RHI/Public/Resources/RhiTextureUpload.h"

#include <cstdint>
#include <filesystem>
#include <vector>

std::vector<std::uint8_t> ReadCookedTexturePayload(const std::filesystem::path& resolvedPath, std::uint64_t maximumDecodedBytes);
std::uint64_t GetCookedTextureDecodeReservation(const std::filesystem::path& texturePath, std::uint64_t maximumDecodedBytes);
RhiTextureUploadDesc DecodeCookedTexture(const std::filesystem::path& resolvedPath, std::vector<std::uint8_t> bytes, std::uint64_t maximumDecodedBytes);
