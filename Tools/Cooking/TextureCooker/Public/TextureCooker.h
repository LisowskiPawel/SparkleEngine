// Cooks a source texture into the texture file the runtime loads.

#pragma once

#include "Assets/Public/Scene/Textures/TextureProperties.h"

#include <filesystem>
#include <string>
#include <vector>

enum class TextureMipPolicy : std::uint8_t
{
	Generate,
	PreserveExisting,
};

enum class TextureColorProcessingPolicy : std::uint8_t
{
	Linear,
	// For photographs of a sky whose sun is a directional light: keeps the sky and takes the sun's disc out.
	LinearWithoutSun,
	SrgbLinearize,
};

enum class TextureHdrEncoding : std::uint8_t
{
	Rgba32Float,
	Bc6h,
};

struct TextureCookPolicy final
{
	TextureColorSpace colorSpace = TextureColorSpace::Linear;
	TextureMipPolicy mipPolicy = TextureMipPolicy::Generate;
	TextureColorProcessingPolicy colorProcessingPolicy = TextureColorProcessingPolicy::Linear;
	TextureGroup textureGroup = TextureGroup::Default;
	TextureDimension dimension = TextureDimension::Texture2D;
	TextureChannelMask channelMask = TextureChannelMask::Rgba;
	TextureHdrEncoding hdrEncoding = TextureHdrEncoding::Rgba32Float;

	bool IsSrgb() const noexcept { return colorSpace == TextureColorSpace::Srgb; }

	bool operator==(const TextureCookPolicy&) const noexcept = default;
};

struct TextureCookRequest final
{
	std::filesystem::path sourcePath;
	std::filesystem::path outputPath;
	TextureCookPolicy policy;

	bool operator==(const TextureCookRequest&) const noexcept = default;
};

// Writes to the cooked path, so the caller decides when the request's output is replaced.
void CookTexture(const TextureCookRequest& request, const std::filesystem::path& cookedPath);

// Whether the alpha of a source texture lies below the cutoff in some places and not in others.
bool HasAlphaCutout(const std::filesystem::path& sourcePath, float cutoff);

// Part of the name of a cooked texture, so textures cooked with different policies do not share a file.
std::string DescribeTextureCookPolicy(const TextureCookPolicy& policy);
void WriteTextureCookRequests(const std::filesystem::path& outputPath, const std::vector<TextureCookRequest>& requests);
std::vector<TextureCookRequest> LoadTextureCookRequests(const std::filesystem::path& inputPath);
