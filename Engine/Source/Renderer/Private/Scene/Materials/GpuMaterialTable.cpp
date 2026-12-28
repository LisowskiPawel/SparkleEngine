// The scene's materials as the GPU holds them: the rows the shaders read and the textures each row binds.

#include "Scene/Materials/GpuMaterialTable.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "GameFramework/Public/Rendering/RenderSceneUpdate.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "ShaderData/MaterialShaderData.h"
#include "Shaders/Material/MaterialShaderFlags.hlsli"
#include "Shaders/Material/MaterialTextureFlags.hlsli"
#include "Shaders/Material/MaterialTextureTableCapacity.hlsli"
#include "Textures/GpuTexture.h"
#include "Textures/TextureCache.h"

#include <algorithm>
#include <array>
#include <cmath>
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
	return {
		.UvLinear = {cosine * mapping.Scale.x, -sine * mapping.Scale.y, sine * mapping.Scale.x, cosine * mapping.Scale.y},
		.UvOffset = mapping.Offset,
		.Strength = mapping.Strength,
		.AddressModes = static_cast<std::uint32_t>(mapping.AddressU) | (static_cast<std::uint32_t>(mapping.AddressV) << 2u)};
}

static MaterialTextures ResolveMaterialTextures(const TextureCache& textureCache, const MaterialDesc& desc, MaterialShaderData& material)
{
	MaterialTextures textures{};
	const std::string emptyPath;
	for (const MaterialTextureSlot& slot : kMaterialTextureSlots)
	{
		const auto reference = std::ranges::find(desc.textureReferences, slot.Group, &MaterialTextureReference::textureGroup);
		const bool bHasReference = reference != desc.textureReferences.end();
		const std::string& path = bHasReference ? reference->texturePath : emptyPath;
		textures[slot.Index] = textureCache.ResolveTextureOrDefault(path, slot.Fallback);
		if (textures[slot.Index] == nullptr)
		{
			Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "A semantic material texture was not loaded.");
		}
		if (bHasReference)
		{
			material.TextureFlags |= GetTextureGroupFlag(slot.Group);
			material.TextureMappings[slot.Index] = BuildTextureMapping(reference->mapping);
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
		if (!bSingle2DImage || texture->Format == PixelFormat::R32_UInt)
		{
			const std::string message = std::format(
				"Material {} texture slot {} binds {} layers with dimension {} and format {}. Material shaders require one 2D image sampled as floating-point values.",
				materialIndex,
				slot,
				texture->ArraySize,
				static_cast<std::uint32_t>(texture->Dimension),
				PixelFormatName(texture->Format));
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

static std::unique_ptr<RhiBindingSet> CreateTextureTable(RhiDescriptorService& descriptors, std::span<const RhiResourceViewHandle> views)
{
	std::unique_ptr<RhiBindingSet> table = descriptors.CreateBindingSet(views);
	if (!table)
	{
		Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "Material texture binding set could not be created from its resource views.");
	}
	return table;
}

static std::uint32_t FindOrAddTexture(std::vector<RhiResourceViewHandle>& sceneTextures, RhiResourceViewHandle view)
{
	const auto existing = std::ranges::find(sceneTextures, view);
	const std::uint32_t index = static_cast<std::uint32_t>(existing - sceneTextures.begin());
	if (existing == sceneTextures.end())
	{
		if (index >= MaterialTextureTableFixedCapacity)
		{
			Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "Scene materials use more textures than the shaders' texture table holds.");
		}
		sceneTextures.push_back(view);
	}
	return index;
}

static std::unique_ptr<RhiBindingSet> BindMaterialTextures(
	RhiDescriptorService& descriptors,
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
	return CreateTextureTable(descriptors, views);
}

// Only light that enters a surface can cross the body behind it, and partial coverage bounds none.
static MaterialTransparency ResolveTransparency(const MaterialProperties& properties) noexcept
{
	if (properties.alphaMode == AlphaMode::Blend)
	{
		return MaterialTransparency::Blended;
	}
	if (properties.transmission <= 0.0f)
	{
		return MaterialTransparency::Opaque;
	}
	return properties.bThinWalled ? MaterialTransparency::Blended : MaterialTransparency::SolidGlass;
}

static bool IsRefractive(const MaterialProperties& properties) noexcept
{
	return ResolveTransparency(properties) == MaterialTransparency::SolidGlass;
}

// Light meets the boundary of a body from both sides, so a one-sided material counts as double sided there (glTF
// KHR_materials_volume, thicknessFactor).
static bool IsDoubleSided(const MaterialProperties& properties) noexcept
{
	return properties.bDoubleSided || IsRefractive(properties);
}

// Extinction from the colour and distance glTF gives (KHR_materials_volume). The floor keeps black finite, as in NVIDIA
// RTXPT (loadHomogeneousVolumeData).
static DirectX::XMFLOAT3 ComputeVolumeExtinction(const MaterialProperties& properties) noexcept
{
	if (!IsRefractive(properties))
	{
		return {};
	}
	const auto computeChannel = [distance = properties.attenuationDistance](float color)
	{
		constexpr float minimumColor = 1.0e-7f;
		return -std::log((std::max) (color, minimumColor)) / distance;
	};
	const DirectX::XMFLOAT3& color = properties.attenuationColor;
	return {computeChannel(color.x), computeChannel(color.y), computeChannel(color.z)};
}

// The shaders reserve zero for empty space, so the source's zero, which stands above all others, becomes the largest value
// (NVIDIA Falcor, InteriorList.slang).
static std::uint32_t ResolveNestedPriority(const MaterialProperties& properties) noexcept
{
	constexpr std::uint32_t highestPriority = 15u;
	return properties.nestedPriority == 0u ? highestPriority : properties.nestedPriority;
}

static bool IsEmissive(const MaterialProperties& properties) noexcept
{
	const DirectX::XMFLOAT3& emissive = properties.emissiveColor;
	return emissive.x > 0.0f || emissive.y > 0.0f || emissive.z > 0.0f;
}

static std::uint32_t ResolveMaterialFlags(const MaterialProperties& properties) noexcept
{
	const std::uint32_t doubleSidedFlag = IsDoubleSided(properties) ? MaterialShaderFlags::DoubleSided : 0u;
	const std::uint32_t refractiveFlag = IsRefractive(properties) ? MaterialShaderFlags::Refractive : 0u;
	return doubleSidedFlag | refractiveFlag;
}

static MaterialShaderData BuildMaterialShaderData(const MaterialProperties& properties) noexcept
{
	return {
		.BaseColor = properties.baseColor,
		.EmissiveColor = properties.emissiveColor,
		.Metallic = properties.metallic,
		.Roughness = properties.roughness,
		.F0 = properties.f0,
		.AlphaCutoff = properties.alphaCutoff,
		.AlphaMode = static_cast<std::uint32_t>(properties.alphaMode),
		.SubsurfaceColor = properties.subsurfaceColor,
		.SubsurfaceStrength = properties.subsurfaceStrength,
		.Transmission = properties.transmission,
		.DiffuseTransmission = properties.diffuseTransmission,
		.VolumeExtinction = ComputeVolumeExtinction(properties),
		.NestedPriority = ResolveNestedPriority(properties),
		.Flags = ResolveMaterialFlags(properties)};
}

GpuMaterialTable::GpuMaterialTable(const RenderMaterialTable& materials, const TextureCache& textures, DynamicRhi& dynamicRhi) :
	m_textureBindingRevision(textures.GetBindingRevision())
{
	// Slot zero of the texture table always holds a texture, so an empty scene still binds a complete table.
	const GpuTexture* tableAnchor = textures.ResolveTextureOrDefault({}, DefaultTexture::White);
	if (tableAnchor == nullptr)
	{
		Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "Material texture table anchor was not loaded.");
	}
	std::vector<RhiResourceViewHandle> sceneTextures{tableAnchor->ShaderResourceView};

	const std::size_t materialCount = materials.Values.size();
	std::vector<MaterialShaderData> rows;
	rows.reserve((std::max) (materialCount, std::size_t{1}));
	m_materials.reserve(materialCount);
	m_rasterTextureTables.reserve(materialCount);
	RhiDescriptorService& descriptors = dynamicRhi.GetDescriptorService();
	for (std::size_t materialIndex = 0; materialIndex < materialCount; ++materialIndex)
	{
		const MaterialDesc& desc = materials.Values[materialIndex];
		MaterialShaderData& row = rows.emplace_back(BuildMaterialShaderData(desc.properties));
		const MaterialTextures materialTextures = ResolveMaterialTextures(textures, desc, row);
		ValidateMaterialTextures(materialTextures, materialIndex);
		row.TextureFlags |= ResolveNormalTextureFlags(*materialTextures[MaterialTextureSlots::Normal]);

		std::unique_ptr<RhiBindingSet> rasterTextureTable = BindMaterialTextures(descriptors, materialTextures, sceneTextures, row);
		const MaterialProperties& properties = desc.properties;
		m_materials.push_back(
			{.alphaMode = properties.alphaMode,
				.transparency = ResolveTransparency(properties),
				.bDoubleSided = IsDoubleSided(properties),
				.bEmissive = IsEmissive(properties),
				.rasterTextureTable = rasterTextureTable->GetTableBinding()});
		m_rasterTextureTables.push_back(std::move(rasterTextureTable));
	}
	// A scene without materials still binds one default row.
	if (rows.empty())
	{
		rows.emplace_back();
	}

	m_textureTable = CreateTextureTable(descriptors, sceneTextures);
	m_materialBuffer = OwnedStructuredBuffer(dynamicRhi.GetResourceService(), std::as_bytes(std::span(rows)), sizeof(MaterialShaderData), L"SceneMaterials");
	if (!m_materialBuffer)
	{
		Diagnostics::Fatal(g_gpuMaterialTableLogger, __FILE__, __LINE__, "Scene material buffer upload failed.");
	}
}
