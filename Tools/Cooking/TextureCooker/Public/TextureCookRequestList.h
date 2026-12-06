#pragma once

#include "Core/Public/Assets/TextureGroup.h"
#include "Core/Public/Assets/TextureProperties.h"

#include <cstdint>
#include <cstddef>
#include <filesystem>
#include <map>
#include <span>
#include <vector>

typedef std::uint64_t TextureAssetId;

inline constexpr TextureAssetId InvalidTextureAssetId = 0;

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
	TextureAssetId assetId = InvalidTextureAssetId;
	std::filesystem::path sourcePath;
	std::filesystem::path outputPath;
	TextureCookPolicy policy;

	bool operator==(const TextureCookRequest&) const noexcept = default;
};

class TextureCookRequestSet final
{
public:
	void Add(const TextureCookRequest& request);
	std::vector<TextureCookRequest> ReleaseRequests();

private:
	std::map<TextureAssetId, TextureCookRequest> m_requests;
};

const char* GetTextureColorSpaceName(TextureColorSpace colorSpace);
const char* GetTextureMipPolicyName(TextureMipPolicy mipPolicy);
const char* GetTextureColorProcessingPolicyName(TextureColorProcessingPolicy colorProcessingPolicy);
const char* GetTextureGroupName(TextureGroup textureGroup);
const char* GetTextureDimensionName(TextureDimension dimension);
const char* GetTextureChannelMaskName(TextureChannelMask channelMask);
const char* GetTextureHdrEncodingName(TextureHdrEncoding hdrEncoding);

void WriteTextureCookRequestList(const std::filesystem::path& outputPath, std::span<const TextureCookRequest> requests);

std::vector<TextureCookRequest> LoadTextureCookRequestList(const std::filesystem::path& inputPath);
