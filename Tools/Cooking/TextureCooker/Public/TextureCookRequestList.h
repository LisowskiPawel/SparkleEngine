#pragma once

#include "Assets/Public/Cooked/TextureGroup.h"
#include "Assets/Public/Cooked/TextureProperties.h"

#include <filesystem>
#include <map>
#include <span>
#include <string>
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

std::string FormatTextureCookPolicy(const TextureCookPolicy& policy, char separator);

void WriteTextureCookRequestList(const std::filesystem::path& outputPath, std::span<const TextureCookRequest> requests);

std::vector<TextureCookRequest> LoadTextureCookRequestList(const std::filesystem::path& inputPath);
std::filesystem::path PreparedTexturePath(const std::filesystem::path& directory, TextureAssetId assetId);
