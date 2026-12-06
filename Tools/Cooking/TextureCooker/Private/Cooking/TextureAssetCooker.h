#pragma once

#include <filesystem>

class TextureCookMemoryLimiter;
struct TextureCookRequest;

void CookTextureAsset(
    const TextureCookRequest& request,
    const std::filesystem::path& resolvedSourcePath,
    const std::filesystem::path& stagedOutputPath,
    TextureCookMemoryLimiter& memoryLimiter,
    TextureCookMemoryLimiter& sourceMemory);
