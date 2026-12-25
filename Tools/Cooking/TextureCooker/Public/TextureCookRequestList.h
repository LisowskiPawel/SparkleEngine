// Describes the texture cook requests the asset cooker hands to the texture cooker.

#pragma once

#include "Assets/Public/Scene/Textures/TextureGroup.h"
#include "Assets/Public/Scene/Textures/TextureProperties.h"

#include <filesystem>
#include <map>
#include <string>
#include <vector>

enum class TextureMipPolicy : std::uint8_t
{
	Generate = 0,
	PreserveExisting = 1,
	NoMips = 2,
};

enum class TextureColorProcessingPolicy : std::uint8_t
{
	Linear = 0,
	SrgbLinearize = 1,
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

	bool IsCube() const noexcept { return dimension == TextureDimension::TextureCube; }

	bool operator==(const TextureCookPolicy&) const noexcept = default;
};

struct TextureCookRequest final
{
	std::filesystem::path sourcePath;
	std::filesystem::path outputPath;
	TextureCookPolicy policy;

	bool operator==(const TextureCookRequest&) const noexcept = default;
};

// Requests in output order. Equal requests share one output.
using TextureCookRequestSet = std::map<std::filesystem::path, TextureCookRequest>;

void AddTextureCookRequest(TextureCookRequestSet& requests, const TextureCookRequest& request);
std::string DescribeTextureCookPolicy(const TextureCookPolicy& policy);

void WriteTextureCookRequestList(const std::filesystem::path& outputPath, const std::vector<TextureCookRequest>& requests);
std::vector<TextureCookRequest> LoadTextureCookRequestList(const std::filesystem::path& inputPath);
