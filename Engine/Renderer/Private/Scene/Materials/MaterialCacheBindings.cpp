#include "PCH.h"

#include "Scene/Materials/MaterialCache.h"

#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Assets/Shaders/Material/MaterialTextureFlags.hlsli"
#include "Core/Public/Hash/HashUtils.h"
#include "RHI/Public/Bindings/RenderBindingSet.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "Scene/Materials/MaterialData.h"
#include "Scene/Materials/RenderMaterialGeneration.h"
#include "ShaderData/MaterialShaderData.h"
#include "Textures/RendererTexture.h"
#include "Textures/TextureCache.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <span>
#include <utility>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_materialCacheLogger, "Renderer.MaterialCache");

using MaterialTextures = std::array<const RendererTexture*, MaterialTextureSlots::Count>;

struct MaterialTextureSlot final
{
	std::uint32_t Index;
	TextureGroup Group;
	DefaultTexture Fallback;
};

static constexpr MaterialTextureSlot materialTextureSlots[] = {
	{MaterialTextureSlots::BaseColor, TextureGroup::Diffuse, DefaultTexture::White},
	{MaterialTextureSlots::Normal, TextureGroup::NormalMap, DefaultTexture::Normal},
	{MaterialTextureSlots::Roughness, TextureGroup::Roughness, DefaultTexture::White},
	{MaterialTextureSlots::Metallic, TextureGroup::Metallic, DefaultTexture::Black},
	{MaterialTextureSlots::Occlusion, TextureGroup::AmbientOcclusion, DefaultTexture::White},
	{MaterialTextureSlots::Emissive, TextureGroup::Emissive, DefaultTexture::Black},
	{MaterialTextureSlots::SubsurfaceColor, TextureGroup::SubsurfaceColor, DefaultTexture::Black},
	{MaterialTextureSlots::SubsurfaceStrength, TextureGroup::SubsurfaceStrength, DefaultTexture::Black}
};

static_assert(std::size(materialTextureSlots) == MaterialTextureSlots::Count);

static MaterialTextureMappingData BuildTextureMapping(const TextureCoordinateMapping& mapping) noexcept
{
	const float cosine = std::cos(mapping.Rotation);
	const float sine = std::sin(mapping.Rotation);
	return {
		.UvLinear = {cosine * mapping.Scale.x, -sine * mapping.Scale.y, sine * mapping.Scale.x, cosine * mapping.Scale.y},
		.UvOffset = mapping.Offset,
		.Strength = mapping.Strength,
		.AddressModes = static_cast<std::uint32_t>(mapping.AddressU) | (static_cast<std::uint32_t>(mapping.AddressV) << 2u)
	};
}

static MaterialTextures ResolveMaterialTextures(const TextureCache& textureCache, const MaterialDesc& desc, MaterialShaderData& material)
{
	MaterialTextures textures{};
	const std::string emptyPath;
	for (const MaterialTextureSlot& slot : materialTextureSlots)
	{
		const auto reference = std::ranges::find(desc.textureReferences, slot.Group, &Assets::CookedTextureReference::textureGroup);
		const bool bHasReference = reference != desc.textureReferences.end();
		const auto& path = bHasReference ? reference->texturePath : emptyPath;
		textures[slot.Index] = textureCache.ResolveTextureOrDefault(path, slot.Fallback);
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
		const RendererTexture* texture = textures[slot];
		if (texture == nullptr)
		{
			continue;
		}
		const bool bSingle2DImage = texture->Dimension == TextureResourceDimension::Texture2D && texture->ArraySize == 1;
		if (!bSingle2DImage || texture->Format == PixelFormat::R32_UInt)
		{
			const auto message = std::format(
				"Material {} texture slot {} binds {} layers with dimension {} and format {}. Material shaders require one 2D image sampled as floating-point values.",
				materialIndex,
				slot,
				texture->ArraySize,
				static_cast<std::uint32_t>(texture->Dimension),
				PixelFormatName(texture->Format));
			Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, message);
		}
	}
}

static std::uint32_t ResolveNormalTextureFlags(const RendererTexture* texture)
{
	if (texture == nullptr)
	{
		return 0u;
	}

	switch (PixelFormatToLinear(texture->Format))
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
			Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "Material normal textures require unsigned BC5 XY or RGB normal samples.");
	}
}

static std::unique_ptr<RenderBindingSet> BuildMaterialTextureBindings(
	RhiDescriptorService& descriptors,
	const MaterialTextures& textures,
	MaterialTextureTable& materialTextureTable,
	MaterialShaderData& shaderData)
{
	auto textureBindingSet = descriptors.CreateBindingSet(RenderBindingSetDesc{.DescriptorType = ERhiDescriptorAllocatorType::ShaderResource, .DescriptorCount = MaterialTextureSlots::Count});

	if (!textureBindingSet || !*textureBindingSet)
	{
		Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "Raster material texture-table allocation failed.");
	}

	std::array<std::uint32_t, MaterialTextureSlots::Count> indices{};
	for (std::uint32_t slot = 0u; slot < textures.size(); ++slot)
	{
		const RendererTexture* texture = textures[slot];
		if (texture == nullptr)
		{
			Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "A semantic material texture was not loaded.");
		}

		const RhiResourceViewHandle textureView = texture->ShaderResourceView;
		if (!textureBindingSet->WriteResourceView(slot, textureView))
		{
			Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "Raster material texture descriptor write failed.");
		}
		indices[slot] = materialTextureTable.GetOrAddTextureIndex(textureView);
	}

	shaderData.TextureIndices0 = DirectX::XMUINT4(indices.data() + MaterialTextureSlots::BaseColor);
	shaderData.TextureIndices1 = DirectX::XMUINT4(indices.data() + MaterialTextureSlots::Occlusion);
	return textureBindingSet;
}

static MaterialShaderData BuildMaterialShaderData(const Assets::MaterialProperties& properties) noexcept
{
	const auto& emissive = properties.emissiveColor;
	const bool bEmissive = emissive.x > 0.0f || emissive.y > 0.0f || emissive.z > 0.0f;
	return {
		.BaseColor = properties.baseColor,
		.EmissiveColor = emissive,
		.Metallic = properties.metallic,
		.Roughness = properties.roughness,
		.F0 = properties.f0,
		.AlphaCutoff = properties.alphaCutoff,
		.AlphaMode = static_cast<std::uint32_t>(properties.alphaMode),
		.SubsurfaceColor = properties.subsurfaceColor,
		.SubsurfaceStrength = properties.subsurfaceStrength,
		.Flags = bEmissive ? MaterialShaderFlags::Emissive : 0u
	};
}

void MaterialCache::BuildMaterialBindings(const RenderMaterialTable& materials, RenderMaterialGeneration& output)
{
	const RendererTexture* tableAnchor = m_textureCache.ResolveTextureOrDefault({}, DefaultTexture::White);
	if (tableAnchor == nullptr)
	{
		Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "Material texture table anchor was not loaded.");
	}
	output.m_textureTable.GetOrAddTextureIndex(tableAnchor->ShaderResourceView);

	const std::size_t materialCount = materials.Values.size();
	std::vector<MaterialShaderData> records;
	records.reserve(std::max(materialCount, std::size_t{1}));
	output.m_materials.reserve(materialCount);
	output.m_rasterTextureTables.reserve(materialCount);
	std::uint64_t contentHash = Hash::ContinueFnv1a64Value(Hash::kFnv64OffsetBasis, static_cast<std::uint64_t>(materialCount));
	auto& descriptors = m_renderHardwareInterface.GetDescriptorService();
	for (std::size_t materialIndex = 0; materialIndex < materialCount; ++materialIndex)
	{
		const MaterialDesc& desc = materials.Values[materialIndex];
		MaterialShaderData& shaderData = records.emplace_back(BuildMaterialShaderData(desc.properties));
		const auto textures = ResolveMaterialTextures(m_textureCache, desc, shaderData);
		ValidateMaterialTextures(textures, materialIndex);
		shaderData.TextureFlags |= ResolveNormalTextureFlags(textures[MaterialTextureSlots::Normal]);

		auto textureBindingSet = BuildMaterialTextureBindings(descriptors, textures, output.m_textureTable, shaderData);
		const RhiDescriptorTableBinding rasterTextureTable = textureBindingSet->GetTableBinding(0u);
		if (!rasterTextureTable)
		{
			Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "Raster material texture table has no GPU binding.");
		}

		const bool bDoubleSided = desc.properties.doubleSided != 0;
		output.m_materials.push_back({
			.gpuHandle = {.Index = static_cast<std::uint32_t>(materialIndex), .Generation = output.GetGeneration()},
			.alphaMode = desc.properties.alphaMode,
			.bDoubleSided = bDoubleSided,
			.rasterTextureTable = rasterTextureTable
		});
		output.m_rasterTextureTables.push_back(std::move(textureBindingSet));
		contentHash = Hash::ContinueFnv1a64Value(contentHash, shaderData);
		contentHash = Hash::ContinueFnv1a64Value(contentHash, static_cast<std::uint8_t>(bDoubleSided));
	}
	if (records.empty())
	{
		records.emplace_back();
	}
	output.m_materialContentHash = contentHash;
	output.m_textureTable.BuildBindingSet(m_renderHardwareInterface);
	output.m_materialBuffer = OwnedStructuredBuffer::Upload(m_renderHardwareInterface.GetResourceService(), std::span<const MaterialShaderData>{records}, L"SceneMaterials");
	if (!output.m_materialBuffer)
	{
		Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "Scene material buffer upload failed.");
	}
}
