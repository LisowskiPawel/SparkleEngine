#pragma once

#include "Cooking/TextureCookMemoryLimiter.h"
#include <DirectXTex.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>

inline constexpr std::size_t MaximumTextureSourceBytes = 128ull * 1024ull * 1024ull;

struct TextureSource final
{
	TextureCookMemoryLimiter::Lease ProcessingMemory;
	DirectX::ScratchImage Images;
};

struct TextureCookPolicy;

DirectX::TexMetadata MakeFlatTextureMetadata(std::int64_t width, std::int64_t height, DXGI_FORMAT format);
std::size_t MeasureTextureProcessingMemory(const DirectX::TexMetadata& metadata, std::size_t fileBytes, const TextureCookPolicy& policy);

TextureSource LoadTextureSource(const std::filesystem::path& requestedPath, const std::filesystem::path& resolvedPath, const TextureCookPolicy& policy, TextureCookMemoryLimiter& processingMemory);
TextureSource LoadExrTextureSource(std::span<const std::uint8_t> bytes, const TextureCookPolicy& policy, TextureCookMemoryLimiter& processingMemory);
TextureSource LoadRasterTextureSource(std::span<const std::uint8_t> bytes, const TextureCookPolicy& policy, TextureCookMemoryLimiter& processingMemory);
