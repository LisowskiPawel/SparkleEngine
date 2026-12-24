#pragma once

#include <DirectXTex.h>

#include <filesystem>
#include <span>

struct TextureCookPolicy;

DirectX::ScratchImage LoadTextureSource(const std::filesystem::path& path, const TextureCookPolicy& policy);
DirectX::ScratchImage LoadExrTextureSource(std::span<const std::uint8_t> bytes);
DirectX::ScratchImage LoadRasterTextureSource(std::span<const std::uint8_t> bytes);

DirectX::ScratchImage CopyDecodedImage(DXGI_FORMAT format, int width, int height, const void* pixels);
void ValidateTextureSource(const DirectX::TexMetadata& metadata, const TextureCookPolicy& policy);
