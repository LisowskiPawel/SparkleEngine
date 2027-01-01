// The scene's materials as the GPU holds them: the rows the shaders read and the textures each row binds.

#include "Scene/Materials/GpuMaterialTable.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "GameFramework/Public/Rendering/RenderSceneUpdate.h"
#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "ShaderData/MaterialShaderData.h"
#include "Shaders/Material/MaterialShaderFlags.hlsli"
#include "Shaders/Material/MaterialTextureFlags.hlsli"
#include "Shaders/Material/MaterialTextureTableCapacity.hlsli"
#include "Textures/GpuTexture.h"
#include "Textures/TextureCache.h"

#include <algorithm>
#include <array>
#include <format>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gpuMaterialTableLogger, "Renderer.GpuMaterialTable");

using MaterialTextures = std::array<const GpuTexture*, MaterialTextureSlots::Count>;

struct MaterialTextureSlot final
{
	std::uint32_t Index;
	TextureGroup Group;
	DefaultTexture Fallback;
};

static constexpr MaterialTextureSlot kMaterialTextureSlots[] = {
	{MaterialTextureSlots::BaseColor, TextureGroup::Diffuse, DefaultTexture::White},
	{MaterialTextureSlots::Normal, TextureGroup::NormalMap, DefaultTexture::Normal},
	{MaterialTextureSlots::Roughness, TextureGroup::Roughness, DefaultTexture::White},
	{MaterialTextureSlots::Metallic, TextureGroup::Metallic, DefaultTexture::Black},
	{MaterialTextureSlots::Occlusion, TextureGroup::AmbientOcclusion, DefaultTexture::White},
	{MaterialTextureSlots::Emissive, TextureGroup::Emissive, DefaultTexture::Black},
	{MaterialTextureSlots::SubsurfaceColor, TextureGroup::SubsurfaceColor, DefaultTexture::Black},
	{MaterialTextureSlots::SubsurfaceStrength, TextureGroup::SubsurfaceStrength, DefaultTexture::Black},
	{MaterialTextureSlots::Transmission, TextureGroup::Transmission, DefaultTexture::White}};

static_assert(std::size(kMaterialTextureSlots) == MaterialTextureSlots::Count);

static MaterialTextureMappingData BuildTextureMapping(const TextureCoordinateMapping& mapping) noexcept
{
	const float cosine = std::cos(mapping.Rotation);
	const float sine = std::sin(mapping.Rotation);
	MaterialTextureMappingData textureMapping = {
		.UvLinear = {cosine * mapping.Scale.x, -sine * mapping.Scale.y, sine * mapping.Scale.x, cosine * mapping.Scale.y},
		.UvOffset = mapping.Offset,
		.Strength = mapping.Strength,
		.AddressModes = static_cast<std::uint32_t>(mapping.AddressU) | (static_cast<std::uint32_t>(mapping.AddressV) << 2u)};
	return textureMapping;
}

static MaterialTextures ResolveMaterialTextures(const TextureCache& textureCache, const MaterialDesc& desc, MaterialShaderData& material)
{
	MaterialTextures textures{};
	const std::string emptyPath;
	for (const MaterialTextureSlot& slot : kMaterialTextureSlots)
	{
		const auto reference = std::ranges::find(desc.TextureReferences, slot.Group, &MaterialTextureReference::TextureGroup);
		const bool bHasReference = reference != desc.TextureReferences.end();
		const std::string& path = bHasReference ? reference->TexturePath : emptyPath;
		textures[slot.Index] = textureCache.ResolveTextureOrDefault(path, slot.Fallback);
		const bool bMissingTextures = textures[slot.Index] == nullptr;
		if (bMissingTextures)
		{
			Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "A semantic material texture was not loaded.");
		}

		if (bHasReference)
		{
			material.TextureFlags |= GetTextureGroupFlag(slot.Group);
			material.TextureMappings[slot.Index] = BuildTextureMapping(reference->Mapping);
		}
	}

	return textures;
}

static void ValidateMaterialTextures(const MaterialTextures& textures, std::size_t materialIndex)
{
	for (std::size_t slot = 0; slot < textures.size(); ++slot)
	{
		const GpuTexture* texture = textures[slot];
		const bool bSingle2DImage = texture->Dimension == RhiTextureDimension::Texture2D && texture->ArraySize == 1;
		const bool bInvalidTexture = !bSingle2DImage || texture->Format == PixelFormat::R32_UInt;
		if (bInvalidTexture)
		{
			const auto formatName = PixelFormatName(texture->Format);
			const std::string message = std::format(
				"Material {} texture slot {} binds {} layers with dimension {} and format {}. Material shaders require one 2D image sampled as floating-point values.",
				materialIndex,
				slot,
				texture->ArraySize,
				static_cast<std::uint32_t>(texture->Dimension),
				formatName);
			Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, message);
		}
	}
}

static std::uint32_t ResolveNormalTextureFlags(const GpuTexture& texture)
{
	switch (PixelFormatToLinear(texture.Format))
	{
		case PixelFormat::BC5_UNorm:
			return 0u;
		case PixelFormat::R8G8B8A8_UNorm:
		case PixelFormat::B8G8R8A8_UNorm:
		case PixelFormat::R16G16B16A16_Float:
		case PixelFormat::R32G32B32A32_Float:
		case PixelFormat::BC1_UNorm:
		case PixelFormat::BC2_UNorm:
		case PixelFormat::BC3_UNorm:
		case PixelFormat::BC7_UNorm:
			return MaterialTextureFlags::RgbNormal;
		default:
			Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "Material normal textures require unsigned BC5 XY or RGB normal samples.");
	}
}

static std::unique_ptr<RhiBindingSet> CreateTextureTable(RhiDescriptorAllocator& descriptors, std::span<const RhiResourceViewHandle> views)
{
	std::unique_ptr<RhiBindingSet> table = descriptors.CreateBindingSet(views);
	const bool bHasTable = static_cast<bool>(table);
	if (!bHasTable)
	{
		Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "Material texture binding set could not be created from its resource views.");
	}

	return table;
}

static std::uint32_t FindOrAddTexture(std::vector<RhiResourceViewHandle>& sceneTextures, RhiResourceViewHandle view)
{
	const auto existing = std::ranges::find(sceneTextures, view);
	const std::uint32_t index = static_cast<std::uint32_t>(existing - sceneTextures.begin());
	const bool bMissingExisting = existing == sceneTextures.end();
	if (bMissingExisting)
	{
		const bool bIndexAtOrAboveLimit = index >= MaterialTextureTableFixedCapacity;
		if (bIndexAtOrAboveLimit)
		{
			Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "Scene materials use more textures than the shaders' texture table holds.");
		}

		sceneTextures.push_back(view);
	}

	return index;
}

static std::unique_ptr<RhiBindingSet> BindMaterialTextures(
	RhiDescriptorAllocator& descriptors,
	const MaterialTextures& textures,
	std::vector<RhiResourceViewHandle>& sceneTextures,
	MaterialShaderData& shaderData)
{
	std::array<RhiResourceViewHandle, MaterialTextureSlots::Count> views;
	for (std::uint32_t slot = 0u; slot < textures.size(); ++slot)
	{
		views[slot] = textures[slot]->ShaderResourceView;
		shaderData.TextureIndices[slot] = FindOrAddTexture(sceneTextures, views[slot]);
	}

	auto bindMaterialTextures = CreateTextureTable(descriptors, views);
	return bindMaterialTextures;
}

// Only light that enters a surface can cross the body behind it, and partial coverage bounds none.
static MaterialTransparency ResolveTransparency(const MaterialProperties& properties) noexcept
{
	const bool bIsBlend = properties.AlphaMode == AlphaMode::Blend;
	if (bIsBlend)
	{
		return MaterialTransparency::Blended;
	}

	const bool bTransmissionFactorAtOrBelowLimit = properties.TransmissionFactor <= 0.0f;
	if (bTransmissionFactorAtOrBelowLimit)
	{
		return MaterialTransparency::Opaque;
	}

	const auto transparency = properties.bThinWalled ? MaterialTransparency::Blended : MaterialTransparency::SolidGlass;
	return transparency;
}

static bool IsRefractive(const MaterialProperties& properties) noexcept
{
	const bool bRefractive = ResolveTransparency(properties) == MaterialTransparency::SolidGlass;
	return bRefractive;
}

// Light meets the boundary of a body from both sides, so a one-sided material counts as double sided there (glTF
// KHR_materials_volume, thicknessFactor).
static bool IsDoubleSided(const MaterialProperties& properties) noexcept
{
	const bool bIsDoubleSided = properties.bDoubleSided || IsRefractive(properties);
	return bIsDoubleSided;
}

static std::uint32_t ResolveMaterialFlags(const MaterialProperties& properties) noexcept
{
	const std::uint32_t doubleSidedFlag = IsDoubleSided(properties) ? MaterialShaderFlags::DoubleSided : 0u;
	const std::uint32_t refractiveFlag = IsRefractive(properties) ? MaterialShaderFlags::Refractive : 0u;
	const auto materialFlags = doubleSidedFlag | refractiveFlag;
	return materialFlags;
}

static MaterialShaderData BuildMaterialShaderData(const MaterialProperties& properties) noexcept
{
	MaterialShaderData materialShaderData = {
		.BaseColor = properties.BaseColor,
		.EmissiveColor = properties.EmissiveColor,
		.Metallic = properties.Metallic,
		.Roughness = properties.Roughness,
		.F0 = properties.F0,
		.AlphaCutoff = properties.AlphaCutoff,
		.AlphaMode = static_cast<std::uint32_t>(properties.AlphaMode),
		.SubsurfaceColor = properties.SubsurfaceColor,
		.SubsurfaceStrength = properties.SubsurfaceStrength,
		.TransmissionFactor = properties.TransmissionFactor,
		.Flags = ResolveMaterialFlags(properties)};
	return materialShaderData;
}

GpuMaterialTable::GpuMaterialTable(const RenderMaterialTable& materials, const TextureCache& textures, DynamicRhi& dynamicRhi) :
	m_textureBindingRevision(textures.GetBindingRevision())
{
	// Slot zero of the texture table always holds a texture, so an empty scene still binds a complete table.
	const GpuTexture* tableAnchor = textures.ResolveTextureOrDefault({}, DefaultTexture::White);
	const bool bMissingTableAnchor = tableAnchor == nullptr;
	if (bMissingTableAnchor)
	{
		Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "Material texture table anchor was not loaded.");
	}

	std::vector<RhiResourceViewHandle> sceneTextures{tableAnchor->ShaderResourceView};

	const std::size_t materialCount = materials.Values.size();
	std::vector<MaterialShaderData> rows;
	rows.reserve((std::max) (materialCount, std::size_t{1}));
	m_materials.reserve(materialCount);
	m_rasterTextureTables.reserve(materialCount);
	RhiDescriptorAllocator& descriptors = dynamicRhi.GetDescriptorAllocator();
	for (std::size_t materialIndex = 0; materialIndex < materialCount; ++materialIndex)
	{
		const MaterialDesc& desc = materials.Values[materialIndex];
		const auto shaderData = BuildMaterialShaderData(desc.Properties);
		MaterialShaderData& row = rows.emplace_back(shaderData);
		const MaterialTextures materialTextures = ResolveMaterialTextures(textures, desc, row);
		ValidateMaterialTextures(materialTextures, materialIndex);
		row.TextureFlags |= ResolveNormalTextureFlags(*materialTextures[MaterialTextureSlots::Normal]);

		std::unique_ptr<RhiBindingSet> rasterTextureTable = BindMaterialTextures(descriptors, materialTextures, sceneTextures, row);
		const MaterialProperties& properties = desc.Properties;
		m_materials.push_back(
			{.AlphaMode = properties.AlphaMode,
				.Transparency = ResolveTransparency(properties),
				.bDoubleSided = IsDoubleSided(properties),
				.RasterTextureTable = rasterTextureTable->GetTableBinding()});
		m_rasterTextureTables.push_back(std::move(rasterTextureTable));
	}

	// A scene without materials still binds one default row.
	const bool bRowsEmpty = rows.empty();
	if (bRowsEmpty)
	{
		rows.emplace_back();
	}

	m_textureTable = CreateTextureTable(descriptors, sceneTextures);
	auto& resourceAllocator = dynamicRhi.GetResourceAllocator();
	m_materialBuffer = OwnedStructuredBuffer(resourceAllocator, std::as_bytes(std::span(rows)), sizeof(MaterialShaderData), L"SceneMaterials");
	const bool bHasMaterialBuffer = static_cast<bool>(m_materialBuffer);
	if (!bHasMaterialBuffer)
	{
		Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "Scene material buffer upload failed.");
	}
}
