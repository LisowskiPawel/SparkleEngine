#include "TextureCooker/Public/TextureCookRequestList.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <nlohmann/json.hpp>

#include <format>

NLOHMANN_JSON_SERIALIZE_ENUM(TextureColorSpace, {{TextureColorSpace::Linear, "linear"}, {TextureColorSpace::Srgb, "srgb"}})
NLOHMANN_JSON_SERIALIZE_ENUM(TextureMipPolicy, {{TextureMipPolicy::Generate, "generate"}, {TextureMipPolicy::PreserveExisting, "preserve-existing"}, {TextureMipPolicy::NoMips, "no-mips"}})
NLOHMANN_JSON_SERIALIZE_ENUM(TextureColorProcessingPolicy, {{TextureColorProcessingPolicy::Linear, "linear"}, {TextureColorProcessingPolicy::SrgbLinearize, "srgb-linearize"}})
NLOHMANN_JSON_SERIALIZE_ENUM(
	TextureGroup,
	{{TextureGroup::Default,
	"default"},
	{TextureGroup::Diffuse,
	"diffuse"},
	{TextureGroup::NormalMap,
	"normal-map"},
	{TextureGroup::Roughness,
	"roughness"},
	{TextureGroup::Metallic,
	"metallic"},
	{TextureGroup::AmbientOcclusion,
	"ambient-occlusion"},
	{TextureGroup::Emissive,
	"emissive"},
	{TextureGroup::SubsurfaceColor,
	"subsurface-color"},
	{TextureGroup::SubsurfaceStrength,
	"subsurface-strength"},
	{TextureGroup::HdrColor,
	"hdr-color"}})
NLOHMANN_JSON_SERIALIZE_ENUM(TextureDimension, {{TextureDimension::Texture2D, "2d"}, {TextureDimension::TextureCube, "cube"}})
NLOHMANN_JSON_SERIALIZE_ENUM(
	TextureChannelMask,
	{{TextureChannelMask::Rgba,
	"rgba"},
	{TextureChannelMask::Red,
	"red"},
	{TextureChannelMask::Green,
	"green"},
	{TextureChannelMask::Blue,
	"blue"},
	{TextureChannelMask::Alpha,
	"alpha"}})
NLOHMANN_JSON_SERIALIZE_ENUM(TextureHdrEncoding, {{TextureHdrEncoding::Rgba32Float, "rgba32f"}, {TextureHdrEncoding::Bc6h, "bc6h"}})
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TextureCookPolicy, colorSpace, mipPolicy, colorProcessingPolicy, textureGroup, dimension, channelMask, hdrEncoding)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TextureCookRequest, sourcePath, outputPath, policy)

void AddTextureCookRequest(TextureCookRequestSet& requests, const TextureCookRequest& request)
{
	if (request.sourcePath.empty() || request.outputPath.empty())
	{
		throw Diagnostics::Error("Texture cook request needs a source and an output path.");
	}
	const auto [existing, bInserted] = requests.try_emplace(request.outputPath, request);
	if (!bInserted && existing->second != request)
	{
		throw Diagnostics::Error("Texture cook requests disagree about output '" + Strings::ToNarrow(request.outputPath.native()) + "'.");
	}
}

std::string DescribeTextureCookPolicy(const TextureCookPolicy& policy)
{
	std::string description;
	for (const auto& value : nlohmann::ordered_json(policy))
	{
		description += value.get<std::string>() + ':';
	}
	return description;
}

void WriteTextureCookRequestList(const std::filesystem::path& outputPath, const std::vector<TextureCookRequest>& requests)
{
	Files::WriteFileTextAtomic(outputPath, nlohmann::ordered_json(requests).dump(1, '\t') + '\n');
}

std::vector<TextureCookRequest> LoadTextureCookRequestList(const std::filesystem::path& inputPath)
{
	try
	{
		const auto text = Files::ReadFileText(inputPath);
		const auto document = nlohmann::json::parse(text);
		auto requests = document.get<std::vector<TextureCookRequest>>();
		// Unknown fields and policy names read as defaults, so an exact document must survive the round trip.
		const auto difference = nlohmann::json::diff(document, requests);
		if (!difference.empty())
		{
			throw Diagnostics::Error("unsupported value at " + difference.front().at("path").get<std::string>());
		}
		return requests;
	}
	catch (const std::exception& error)
	{
		throw Diagnostics::Error(std::format("Texture request file '{}': {}", Strings::ToNarrow(inputPath.native()), error.what()));
	}
}
