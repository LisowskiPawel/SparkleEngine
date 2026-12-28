// The stored form of texture cook requests: the lists content authors write and the words that name a policy.

#include "TextureCooker/Public/TextureCooker.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <nlohmann/json.hpp>

#include <format>

NLOHMANN_JSON_SERIALIZE_ENUM(TextureColorSpace, {{TextureColorSpace::Linear, "linear"}, {TextureColorSpace::Srgb, "srgb"}})
NLOHMANN_JSON_SERIALIZE_ENUM(TextureMipPolicy, {{TextureMipPolicy::Generate, "generate"}, {TextureMipPolicy::PreserveExisting, "preserve-existing"}})
NLOHMANN_JSON_SERIALIZE_ENUM(
	TextureColorProcessingPolicy,
	{
		{TextureColorProcessingPolicy::Linear, "linear"},
		{TextureColorProcessingPolicy::LinearWithoutSun, "linear-without-sun"},
		{TextureColorProcessingPolicy::SrgbLinearize, "srgb-linearize"},
	})
NLOHMANN_JSON_SERIALIZE_ENUM(
	TextureGroup,
	{
		{TextureGroup::Default, "default"},
		{TextureGroup::Diffuse, "diffuse"},
		{TextureGroup::NormalMap, "normal-map"},
		{TextureGroup::Roughness, "roughness"},
		{TextureGroup::Metallic, "metallic"},
		{TextureGroup::AmbientOcclusion, "ambient-occlusion"},
		{TextureGroup::Emissive, "emissive"},
		{TextureGroup::SubsurfaceColor, "subsurface-color"},
		{TextureGroup::SubsurfaceStrength, "subsurface-strength"},
		{TextureGroup::Transmission, "transmission"},
		{TextureGroup::HdrColor, "hdr-color"},
	})
NLOHMANN_JSON_SERIALIZE_ENUM(TextureDimension, {{TextureDimension::Texture2D, "2d"}, {TextureDimension::TextureCube, "cube"}})
NLOHMANN_JSON_SERIALIZE_ENUM(
	TextureChannelMask,
	{
		{TextureChannelMask::Rgba, "rgba"},
		{TextureChannelMask::Red, "red"},
		{TextureChannelMask::Green, "green"},
		{TextureChannelMask::Blue, "blue"},
		{TextureChannelMask::Alpha, "alpha"},
	})
NLOHMANN_JSON_SERIALIZE_ENUM(TextureHdrEncoding, {{TextureHdrEncoding::Rgba32Float, "rgba32f"}, {TextureHdrEncoding::Bc6h, "bc6h"}})
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TextureCookPolicy, colorSpace, mipPolicy, colorProcessingPolicy, textureGroup, dimension, channelMask, hdrEncoding)

// A group shares one policy. File order survives a cache round trip.
struct TextureFile final
{
	std::filesystem::path sourcePath;
	std::filesystem::path outputPath;
};

struct TextureGroupRequests final
{
	TextureCookPolicy policy;
	std::vector<TextureFile> files;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TextureFile, sourcePath, outputPath)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TextureGroupRequests, policy, files)

std::string DescribeTextureCookPolicy(const TextureCookPolicy& policy)
{
	std::string description;
	for (const auto& value : nlohmann::ordered_json(policy))
	{
		description += value.get<std::string>() + ':';
	}
	return description;
}

void WriteTextureCookRequests(const std::filesystem::path& outputPath, const std::vector<TextureCookRequest>& requests)
{
	std::vector<TextureGroupRequests> groups;
	for (const TextureCookRequest& request : requests)
	{
		if (groups.empty() || groups.back().policy != request.policy)
		{
			groups.push_back({.policy = request.policy});
		}
		groups.back().files.emplace_back(request.sourcePath, request.outputPath);
	}
	Files::WriteFileTextAtomic(outputPath, nlohmann::ordered_json(groups).dump(1, '\t') + '\n');
}

std::vector<TextureCookRequest> LoadTextureCookRequests(const std::filesystem::path& inputPath)
{
	try
	{
		const auto text = Files::ReadFileText(inputPath);
		const auto document = nlohmann::json::parse(text);
		const auto groups = document.get<std::vector<TextureGroupRequests>>();
		// Unknown fields and policy names read as defaults, so an exact document must survive the round trip.
		const auto difference = nlohmann::json::diff(document, groups);
		if (!difference.empty())
		{
			throw Diagnostics::Error("unsupported value at " + difference.front().at("path").get<std::string>());
		}
		std::vector<TextureCookRequest> requests;
		for (const TextureGroupRequests& group : groups)
		{
			for (const TextureFile& file : group.files)
			{
				requests.emplace_back(file.sourcePath, file.outputPath, group.policy);
			}
		}
		return requests;
	}
	catch (const std::exception& error)
	{
		throw Diagnostics::Error(std::format("Texture request file '{}': {}", Strings::ToNarrow(inputPath.native()), error.what()));
	}
}
