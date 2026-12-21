#pragma once

#include "Cooking/TextureCookMemoryLimiter.h"
#include <DirectXTex.h>

#include <filesystem>
#include <span>
#include <string_view>

inline constexpr std::size_t MaximumTextureSourceBytes = 128ull * 1024ull * 1024ull;

struct TextureCookPolicy;

struct TextureSource final
{
	TextureSource(const DirectX::TexMetadata& metadata, std::size_t fileBytes, const TextureCookPolicy& policy, TextureCookMemoryLimiter& limiter);

	void CopyFlatImage(const DirectX::TexMetadata& metadata, int width, int height, const void* pixels, std::string_view kind);

	TextureCookMemoryLimiter::Lease ProcessingMemory;
	DirectX::ScratchImage Images;
};

DirectX::TexMetadata MakeFlatTextureMetadata(std::int64_t width, std::int64_t height, DXGI_FORMAT format);

TextureSource LoadTextureSource(const std::filesystem::path& requestedPath, const std::filesystem::path& resolvedPath, const TextureCookPolicy& policy, TextureCookMemoryLimiter& processingMemory);
TextureSource LoadExrTextureSource(std::span<const std::uint8_t> bytes, const TextureCookPolicy& policy, TextureCookMemoryLimiter& processingMemory);
TextureSource LoadRasterTextureSource(std::span<const std::uint8_t> bytes, const TextureCookPolicy& policy, TextureCookMemoryLimiter& processingMemory);
