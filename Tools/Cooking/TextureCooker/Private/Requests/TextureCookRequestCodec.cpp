#include "TextureCookRequestCodec.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Strings/StringUtils.h"

#include <span>
#include <sstream>

namespace TextureCookRequestEncoding
{
	// Each table follows the values of its policy enum.
	static constexpr const char* ColorSpaces[] = {"linear", "srgb"};
	static constexpr const char* MipPolicies[] = {"generate", "preserve-existing", "no-mips"};
	static constexpr const char* ColorProcessingPolicies[] = {"linear", "srgb-linearize"};
	static constexpr const char* Groups[] = {"default", "diffuse", "normal-map", "roughness", "metallic", "ambient-occlusion", "emissive", "subsurface-color", "subsurface-strength", "hdr-color"};
	static constexpr const char* Dimensions[] = {"2d", "cube"};
	static constexpr const char* Channels[] = {"rgba", "red", "green", "blue", "alpha"};
	static constexpr const char* HdrEncodings[] = {"rgba32f", "bc6h"};

	static std::size_t FindPolicy(std::string_view value, std::span<const char* const> names)
	{
		for (std::size_t index = 0; index < names.size(); ++index)
		{
			if (Strings::EqualsIgnoreCase(value, names[index]))
			{
				return index;
			}
		}
		throw Diagnostics::Error("Unknown texture request policy '" + std::string(value) + "'.");
	}

	static const char* GetPolicyName(std::size_t index, std::span<const char* const> names)
	{
		if (index < names.size())
		{
			return names[index];
		}
		throw Diagnostics::Error("Unknown texture request policy value.");
	}

	static constexpr std::size_t FieldCount = 10;

	static TextureAssetId ParseAssetId(std::string_view value)
	{
		std::uint64_t parsedAssetId = 0;
		if (!Formatting::TryParseHexUInt64(value, parsedAssetId))
		{
			throw Diagnostics::Error("Texture cook request entry has an invalid asset id '" + std::string(value) + "'.");
		}
		return static_cast<TextureAssetId>(parsedAssetId);
	}

	static std::filesystem::path ParsePath(std::string_view value)
	{
		return std::filesystem::path(Strings::ToWide(value)).lexically_normal();
	}

	static std::string FormatPath(const std::filesystem::path& path)
	{
		const std::string formatted = Strings::ToNarrow(path.generic_wstring());
		if (formatted.find_first_of(std::string_view("|\r\n\0", 4)) != std::string::npos)
		{
			throw Diagnostics::Error("Texture cook request paths cannot contain pipe, CR, LF or NUL characters.");
		}
		return formatted;
	}
}

using namespace TextureCookRequestEncoding;

TextureCookRequest TextureCookRequestCodec::ParseLine(std::string_view line)
{
	const auto fields = Strings::Split(line, '|');
	if (fields.size() != FieldCount)
	{
		throw Diagnostics::Error("Texture cook request entry is malformed.");
	}
	TextureCookRequest request;
	request.assetId = ParseAssetId(fields[0]);
	request.policy.colorSpace = static_cast<TextureColorSpace>(FindPolicy(fields[1], ColorSpaces));
	request.policy.mipPolicy = static_cast<TextureMipPolicy>(FindPolicy(fields[2], MipPolicies));
	request.policy.colorProcessingPolicy = static_cast<TextureColorProcessingPolicy>(FindPolicy(fields[3], ColorProcessingPolicies));
	request.policy.textureGroup = static_cast<TextureGroup>(FindPolicy(fields[4], Groups));
	request.policy.dimension = static_cast<TextureDimension>(FindPolicy(fields[5], Dimensions));
	request.policy.channelMask = static_cast<TextureChannelMask>(FindPolicy(fields[6], Channels));
	request.policy.hdrEncoding = static_cast<TextureHdrEncoding>(FindPolicy(fields[7], HdrEncodings));
	request.outputPath = ParsePath(fields[8]);
	request.sourcePath = ParsePath(fields[9]);
	return request;
}

std::string TextureCookRequestCodec::FormatLine(const TextureCookRequest& request)
{
	std::ostringstream output;
	output << Formatting::FormatHexUInt64(request.assetId) << '|' << GetTextureColorSpaceName(request.policy.colorSpace) << '|' << GetTextureMipPolicyName(request.policy.mipPolicy) << '|'
	       << GetTextureColorProcessingPolicyName(request.policy.colorProcessingPolicy) << '|' << GetTextureGroupName(request.policy.textureGroup) << '|'
	       << GetTextureDimensionName(request.policy.dimension) << '|' << GetTextureChannelMaskName(request.policy.channelMask) << '|' << GetTextureHdrEncodingName(request.policy.hdrEncoding) << '|'
	       << FormatPath(request.outputPath) << '|' << FormatPath(request.sourcePath);
	return output.str();
}

const char* GetTextureColorSpaceName(TextureColorSpace value)
{
	return GetPolicyName(static_cast<std::size_t>(value), ColorSpaces);
}

const char* GetTextureMipPolicyName(TextureMipPolicy value)
{
	return GetPolicyName(static_cast<std::size_t>(value), MipPolicies);
}

const char* GetTextureColorProcessingPolicyName(TextureColorProcessingPolicy value)
{
	return GetPolicyName(static_cast<std::size_t>(value), ColorProcessingPolicies);
}

const char* GetTextureGroupName(TextureGroup value)
{
	return GetPolicyName(static_cast<std::size_t>(value), Groups);
}

const char* GetTextureDimensionName(TextureDimension value)
{
	return GetPolicyName(static_cast<std::size_t>(value), Dimensions);
}

const char* GetTextureChannelMaskName(TextureChannelMask value)
{
	return GetPolicyName(static_cast<std::size_t>(value), Channels);
}

const char* GetTextureHdrEncodingName(TextureHdrEncoding value)
{
	return GetPolicyName(static_cast<std::size_t>(value), HdrEncodings);
}
