#include "PCH.h"
#include "Core/Public/Paths/CookedAssetPaths.h"

#include "TextureCookRequestBuilder.h"
#include "MaterialCooker.h"
#include "TextureCookRequestList.h"
#include "Types/ImportedMaterial.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Core/Public/Paths/PathUtils.h"

#include <string>
#include <string_view>

struct TextureSourceLocation final
{
	std::string_view rootName;
	std::string_view cookedDirectory;
	std::filesystem::path relativePath;
};

static TextureColorSpace ResolveColorSpace(TextureGroup textureGroup, std::wstring_view extension);
static TextureSourceLocation ResolveSourceLocation(const std::filesystem::path& sourcePath);

static std::string BuildTextureSourceKey(const TextureCookPolicy& policy, const TextureSourceLocation& location)
{
	return std::string(location.rootName) + ":" + GetTextureColorSpaceName(policy.colorSpace) + ":" + GetTextureMipPolicyName(policy.mipPolicy) + ":"
	    + GetTextureColorProcessingPolicyName(policy.colorProcessingPolicy) + ":" + GetTextureGroupName(policy.textureGroup) + ":" + GetTextureDimensionName(policy.dimension) + ":"
	    + GetTextureChannelMaskName(policy.channelMask) + ":" + GetTextureHdrEncodingName(policy.hdrEncoding) + ":" + location.relativePath.generic_string();
}

static std::filesystem::path BuildTextureOutputPath(TextureAssetId assetId, const TextureSourceLocation& location)
{
	std::filesystem::path cookedRelativePath = std::filesystem::path(location.cookedDirectory) / location.relativePath;
	cookedRelativePath.replace_extension("." + Formatting::FormatHexUInt64(assetId) + ".stex");
	return Filesystem::GetCookedTextureRootPath() / cookedRelativePath;
}

TextureCookRequest BuildTextureCookRequest(const ImportedTextureSource& textureSource)
{
	TextureCookRequest request;
	request.sourcePath = textureSource.sourcePath;
	const auto extension = Paths::GetLowercaseExtension(textureSource.sourcePath);
	request.policy.colorSpace = ResolveColorSpace(textureSource.textureGroup, extension);
	request.policy.mipPolicy = extension == L".dds" ? TextureMipPolicy::PreserveExisting : TextureMipPolicy::Generate;
	request.policy.colorProcessingPolicy = request.policy.IsSrgb() ? TextureColorProcessingPolicy::SrgbLinearize : TextureColorProcessingPolicy::Linear;
	request.policy.textureGroup = textureSource.textureGroup;
	request.policy.channelMask = textureSource.channelMask;
	const TextureSourceLocation location = ResolveSourceLocation(request.sourcePath);
	const std::string sourceKey = BuildTextureSourceKey(request.policy, location);
	request.assetId = Hash::Fnv1a64(sourceKey);
	request.outputPath = BuildTextureOutputPath(request.assetId, location);
	return request;
}

std::vector<TextureCookRequest> MaterialCooker::CollectTextureCookRequests(std::span<const ImportedMaterial> materials)
{
	std::vector<TextureCookRequest> requests;
	for (const ImportedMaterial& material : materials)
	{
		for (const ImportedTextureSource& textureSource : material.textureSources)
		{
			requests.push_back(BuildTextureCookRequest(textureSource));
		}
	}
	return requests;
}

static TextureColorSpace ResolveColorSpace(TextureGroup textureGroup, std::wstring_view extension)
{
	const bool bDiffuseOrEmissive = textureGroup == TextureGroup::Diffuse || textureGroup == TextureGroup::Emissive;
	const bool bColorTexture = bDiffuseOrEmissive || textureGroup == TextureGroup::SubsurfaceColor;
	const bool bRadiance = extension == L".hdr" || extension == L".hdri";
	const bool bLinearHdr = bRadiance || extension == L".exr";
	return bColorTexture && !bLinearHdr ? TextureColorSpace::Srgb : TextureColorSpace::Linear;
}

static TextureSourceLocation ResolveSourceLocation(const std::filesystem::path& sourcePath)
{
	const std::filesystem::path& projectRoot = Filesystem::GetProjectPath();
	if (const auto relativePath = Paths::TryMakeRelativeUnderRoot(sourcePath, projectRoot))
	{
		return {"project", "Project", *relativePath};
	}

	const std::filesystem::path& engineRoot = Filesystem::GetEnginePath();
	if (const auto relativePath = Paths::TryMakeRelativeUnderRoot(sourcePath, engineRoot))
	{
		return {"engine", "Engine", *relativePath};
	}

	throw Diagnostics::Error(
	    "Source texture path must be under the project or engine root "
	    "to derive its cooked texture identity and output path: '"
	    + sourcePath.string() + "'.");
}
