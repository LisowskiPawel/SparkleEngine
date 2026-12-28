// Prepares imported materials for the runtime: their descriptions and the textures that must be cooked for them.

#include "MaterialCooker/Public/MaterialCooker.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Hash/FnvHash.h"
#include "Core/Public/Paths/PathUtils.h"
#include "SourceImporters/Public/SourceSceneImporter.h"
#include "TextureCooker/Public/TextureCooker.h"

#include <algorithm>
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
	if (sourcePath.parent_path() == EmbeddedImageDirectory())
	{
		return {"embedded", "Embedded", sourcePath.filename()};
	}
	throw Diagnostics::Error(std::format("Invalid source texture location: '{}'.", sourcePath.string()));
}

static TextureCookRequest BuildTextureCookRequest(const ImportedTextureSource& textureSource)
{
	TextureCookRequest request;
	request.sourcePath = textureSource.sourcePath;
	const std::wstring extension = Paths::GetLowercaseExtension(textureSource.sourcePath);
	request.policy.colorSpace = ResolveColorSpace(textureSource.textureGroup, extension);
	request.policy.mipPolicy = extension == L".dds" ? TextureMipPolicy::PreserveExisting : TextureMipPolicy::Generate;
	request.policy.colorProcessingPolicy = request.policy.IsSrgb() ? TextureColorProcessingPolicy::SrgbLinearize : TextureColorProcessingPolicy::Linear;
	request.policy.textureGroup = textureSource.textureGroup;
	request.policy.channelMask = textureSource.channelMask;

	const auto [rootName, cookedDirectory, relativePath] = ResolveSourceLocation(request.sourcePath);
	const std::string policy = DescribeTextureCookPolicy(request.policy);
	const std::uint64_t identity = Hash::Fnv1a64(std::format("{}:{}{}", rootName, policy, relativePath.generic_string()));
	request.outputPath = Filesystem::GetCookedTextureRootPath() / cookedDirectory / relativePath;
	request.outputPath.replace_extension(std::format(".{}.stex", Formatting::FormatHexUInt64(identity)));
	return request;
}

static MaterialTextureReference BuildTextureReference(const ImportedTextureSource& texture)
{
	const TextureCookRequest request = BuildTextureCookRequest(texture);
	const std::filesystem::path cookedPath = request.outputPath.lexically_relative(Filesystem::GetCookedAssetRootPath());
	return {.texturePath = cookedPath.generic_string(), .textureGroup = request.policy.textureGroup, .mapping = texture.mapping};
}

// Falcor clips such a material when some of its alpha lies below the cutoff. A map without any solid texel would erase the
// whole surface, as on Bistro's tablecloths, and is taken for one without opacity.
static AlphaMode ResolveAlphaMode(const ImportedMaterial& material)
{
	const auto baseColor = std::ranges::find(material.textureSources, TextureGroup::Diffuse, &ImportedTextureSource::textureGroup);
	const bool bDecidedByTexture = material.bOpacityInBaseColor && baseColor != material.textureSources.end();
	const bool bCutout = bDecidedByTexture && material.properties.alphaMode == AlphaMode::Opaque && HasAlphaCutout(baseColor->sourcePath, material.properties.alphaCutoff);
	return bCutout ? AlphaMode::Mask : material.properties.alphaMode;
}

std::vector<MaterialDesc> MaterialCooker::BuildMaterials(std::span<const ImportedMaterial> materials)
{
	std::vector<MaterialDesc> descriptions;
	descriptions.reserve(materials.size());
	for (const ImportedMaterial& imported : materials)
	{
		MaterialDesc& material = descriptions.emplace_back();
		material.properties = imported.properties;
		material.properties.alphaMode = ResolveAlphaMode(imported);
		material.textureReferences.reserve(imported.textureSources.size());
		for (const ImportedTextureSource& texture : imported.textureSources)
		{
			MaterialTextureReference reference = BuildTextureReference(texture);
			material.textureReferences.push_back(std::move(reference));
		}
	}
	return descriptions;
}

std::vector<TextureCookRequest> MaterialCooker::CollectTextureCookRequests(std::span<const ImportedMaterial> materials)
{
	std::vector<TextureCookRequest> requests;
	for (const ImportedMaterial& material : materials)
	{
		for (const ImportedTextureSource& textureSource : material.textureSources)
		{
			TextureCookRequest request = BuildTextureCookRequest(textureSource);
			requests.push_back(std::move(request));
		}
	}
	return requests;
}
