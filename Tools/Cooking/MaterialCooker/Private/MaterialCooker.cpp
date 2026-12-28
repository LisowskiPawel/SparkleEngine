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

#include <format>
#include <string_view>
#include <utility>

struct TextureSourceLocation final
{
	std::string_view RootName;
	std::string_view CookedDirectory;
	std::filesystem::path RelativePath;
};

static TextureColorSpace ResolveColorSpace(TextureGroup textureGroup, std::wstring_view extension)
{
	const bool bDiffuseOrEmissive = textureGroup == TextureGroup::Diffuse || textureGroup == TextureGroup::Emissive;
	const bool bColorTexture = bDiffuseOrEmissive || textureGroup == TextureGroup::SubsurfaceColor;
	const bool bExrOrHdr = extension == L".exr" || extension == L".hdr";
	const bool bLinearHdr = bExrOrHdr || extension == L".hdri";
	const auto colorSpace = bColorTexture && !bLinearHdr ? TextureColorSpace::Srgb : TextureColorSpace::Linear;
	return colorSpace;
}

static TextureSourceLocation ResolveSourceLocation(const std::filesystem::path& sourcePath)
{
	const auto& projectRoot = Filesystem::GetProjectPath();
	{
		auto relativePath = Paths::TryMakeRelativeUnderRoot(sourcePath, projectRoot);
		const bool bHasRelativePath = static_cast<bool>(relativePath);
		if (bHasRelativePath)
		{
			TextureSourceLocation sourceLocation = {"project", "Project", std::move(*relativePath)};
			return sourceLocation;
		}
	}

	const auto& engineRoot = Filesystem::GetEnginePath();
	{
		auto relativePath = Paths::TryMakeRelativeUnderRoot(sourcePath, engineRoot);
		const bool bRelativePathPresent = static_cast<bool>(relativePath);
		if (bRelativePathPresent)
		{
			TextureSourceLocation resolvedSourceLocation = {"engine", "Engine", std::move(*relativePath)};
			return resolvedSourceLocation;
		}
	}

	const bool bIsEmbeddedImage = IsEmbeddedImage(sourcePath);
	if (bIsEmbeddedImage)
	{
		TextureSourceLocation resolvedSourceLocation2 = {"embedded", "Embedded", sourcePath.filename()};
		return resolvedSourceLocation2;
	}

	const auto sourcePathText = sourcePath.string();
	const std::string message = std::format("Invalid source texture location: '{}'.", sourcePathText);
	throw Diagnostics::Error(message);
}

static TextureCookRequest BuildTextureCookRequest(const ImportedTextureSource& textureSource, TextureGroup group, TextureChannelMask mask)
{
	TextureCookRequest request;
	request.SourcePath = textureSource.SourcePath;
	const std::wstring extension = Paths::GetLowercaseExtension(textureSource.SourcePath);
	request.Policy.colorSpace = ResolveColorSpace(group, extension);
	request.Policy.textureGroup = group;
	request.Policy.channelMask = mask;

	const auto [rootName, cookedDirectory, relativePath] = ResolveSourceLocation(request.SourcePath);
	const std::string policy = DescribeTextureCookPolicy(request.Policy);
	const auto relativePathText = relativePath.generic_string();
	const std::string textureKey = std::format("{}:{}{}", rootName, policy, relativePathText);
	const std::uint64_t identity = Hash::Fnv1a64(textureKey);

	request.OutputPath = Filesystem::GetCookedTextureRootPath() / cookedDirectory / relativePath;
	const auto hex = Formatting::FormatHexUInt64(identity);
	const auto textureExtension = std::format(".{}.stex", hex);
	request.OutputPath.replace_extension(textureExtension);

	return request;
}

// Both cook stages must agree on the output path and UV mapping of every material input.
static void ForEachMaterialTexture(const ImportedMaterial& material, auto&& emit)
{
	using enum TextureChannelMask;

	const auto* metallicRoughness = material.FindTexture(PackedTexture::MetallicRoughness);
	for (const ImportedTextureSource& texture : material.TextureSources)
	{
		const auto bind = [&](TextureGroup group, TextureChannelMask mask)
		{
			auto request = BuildTextureCookRequest(texture, group, mask);
			emit(std::move(request), texture.Mapping);
		};

		{
			const auto* group = std::get_if<TextureGroup>(&texture.Slot);
			const bool bHasGroup = static_cast<bool>(group);
			if (bHasGroup)
			{
				// A glTF occlusion view can share the metallic-roughness image with its own strength and transform.
				const bool bMayShareOcclusion = *group == TextureGroup::AmbientOcclusion && metallicRoughness;
				const bool bSharedOcclusion = bMayShareOcclusion && metallicRoughness->SourcePath == texture.SourcePath;
				bind(*group, bSharedOcclusion ? Red : Rgba);
				continue;
			}
		}

		const bool bIsOcclusionRoughnessMetallic = std::get<PackedTexture>(texture.Slot) == PackedTexture::OcclusionRoughnessMetallic;
		if (bIsOcclusionRoughnessMetallic)
		{
			bind(TextureGroup::AmbientOcclusion, Red);
		}

		bind(TextureGroup::Roughness, Green);
		bind(TextureGroup::Metallic, Blue);
	}
}

std::vector<MaterialDesc> MaterialCooker::BuildMaterials(std::span<const ImportedMaterial> materials)
{
	std::vector<MaterialDesc> descriptions;
	const auto materialCount = materials.size();
	descriptions.reserve(materialCount);
	for (const ImportedMaterial& imported : materials)
	{
		MaterialDesc& material = descriptions.emplace_back();
		material.Properties = imported.Properties;

		ForEachMaterialTexture(
			imported,
			[&](const TextureCookRequest& request, const TextureCoordinateMapping& mapping)
			{
				const auto cookedAssetRootPath = Filesystem::GetCookedAssetRootPath();
				const auto path = request.OutputPath.lexically_relative(cookedAssetRootPath);
				material.TextureReferences.push_back({.TexturePath = path.generic_string(), .TextureGroup = request.Policy.textureGroup, .Mapping = mapping});
			});
	}

	return descriptions;
}

std::vector<TextureCookRequest> MaterialCooker::CollectTextureCookRequests(std::span<const ImportedMaterial> materials)
{
	std::vector<TextureCookRequest> requests;
	for (const ImportedMaterial& material : materials)
	{
		ForEachMaterialTexture(material, [&](TextureCookRequest request, const TextureCoordinateMapping&) { requests.push_back(std::move(request)); });
	}

	return requests;
}
