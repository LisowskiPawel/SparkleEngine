#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include "TextureCookRequestBuilder.h"
#include "MaterialCooker/Public/MaterialCooker.h"
#include "TextureCooker/Public/TextureCookRequestList.h"
#include "SourceImporters/Public/Types/ImportedMaterial.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Hash/FnvHash.h"
#include "Core/Public/Paths/PathUtils.h"

#include <format>
#include <string_view>
#include <utility>

struct TextureSourceLocation final
{
	std::string_view rootName;
	std::string_view cookedDirectory;
	std::filesystem::path relativePath;
};

static TextureColorSpace ResolveColorSpace(TextureGroup textureGroup, std::wstring_view extension)
{
	const bool bDiffuseOrEmissive = textureGroup == TextureGroup::Diffuse || textureGroup == TextureGroup::Emissive;
	const bool bColorTexture = bDiffuseOrEmissive || textureGroup == TextureGroup::SubsurfaceColor;
	const bool bLinearHdr = extension == L".exr";
	return bColorTexture && !bLinearHdr ? TextureColorSpace::Srgb : TextureColorSpace::Linear;
}

static TextureSourceLocation ResolveSourceLocation(const std::filesystem::path& sourcePath)
{
	if (auto relativePath = Paths::TryMakeRelativeUnderRoot(sourcePath, Filesystem::GetProjectPath()))
	{
		return {"project", "Project", std::move(*relativePath)};
	}
	if (auto relativePath = Paths::TryMakeRelativeUnderRoot(sourcePath, Filesystem::GetEnginePath()))
	{
		return {"engine", "Engine", std::move(*relativePath)};
	}
	throw Diagnostics::Error(std::format("Source texture must be under the project or engine root: '{}'.", sourcePath.string()));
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

	const auto [rootName, cookedDirectory, relativePath] = ResolveSourceLocation(request.sourcePath);
	const auto identity = Hash::Fnv1a64(std::format("{}:{}{}", rootName, DescribeTextureCookPolicy(request.policy), relativePath.generic_string()));
	request.outputPath = Filesystem::GetCookedTextureRootPath() / cookedDirectory / relativePath;
	request.outputPath.replace_extension(std::format(".{}.stex", Formatting::FormatHexUInt64(identity)));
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
