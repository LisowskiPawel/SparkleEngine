#include "PCH.h"

#include "Scene/Materials/MaterialCache.h"

#include "Assets/Shaders/Material/MaterialTextureFlags.hlsli"
#include "RHI/Public/Bindings/RenderBindingSet.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "Scene/Materials/MaterialData.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Scene/Materials/RenderMaterialGeneration.h"
#include "Textures/RendererTexture.h"
#include "Textures/TextureCache.h"

#include <array>
#include <format>
#include <span>
#include <utility>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_materialCacheLogger, "Renderer.MaterialCache");

using MaterialTextures = std::array<const RendererTexture*, MaterialTextureSlots::Count>;

static MaterialTextures ResolveMaterialTextures(TextureCache& textureCache, const MaterialDesc& desc)
{
	return {
		textureCache.ResolveTextureReferenceOrSemanticDefault(desc.FindTextureReference(TextureGroup::Diffuse), DefaultTexture::White),
		textureCache.ResolveTextureReferenceOrSemanticDefault(desc.FindTextureReference(TextureGroup::NormalMap), DefaultTexture::Normal),
		textureCache.ResolveTextureReferenceOrSemanticDefault(desc.FindTextureReference(TextureGroup::Roughness), DefaultTexture::White),
		textureCache.ResolveTextureReferenceOrSemanticDefault(desc.FindTextureReference(TextureGroup::Metallic), DefaultTexture::Black),
		textureCache.ResolveTextureReferenceOrSemanticDefault(desc.FindTextureReference(TextureGroup::AmbientOcclusion), DefaultTexture::White),
		textureCache.ResolveTextureReferenceOrSemanticDefault(desc.FindTextureReference(TextureGroup::Emissive), DefaultTexture::Black),
		textureCache.ResolveTextureReferenceOrSemanticDefault(desc.FindTextureReference(TextureGroup::SubsurfaceColor), DefaultTexture::Black),
		textureCache.ResolveTextureReferenceOrSemanticDefault(desc.FindTextureReference(TextureGroup::SubsurfaceStrength), DefaultTexture::Black)
	};
}

static void ValidateMaterialTextures(const MaterialTextures& textures, std::uint32_t materialIndex)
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
	MaterialData& material)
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

	material.shaderData.TextureIndices0 = DirectX::XMUINT4(indices.data() + MaterialTextureSlots::BaseColor);
	material.shaderData.TextureIndices1 = DirectX::XMUINT4(indices.data() + MaterialTextureSlots::Occlusion);
	material.rasterTextureTable = textureBindingSet->GetTableBinding(0u);
	if (!material.rasterTextureTable)
	{
		Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "Raster material texture table has no GPU binding.");
	}

	return textureBindingSet;
}

void MaterialCache::BuildMaterial(const MaterialDesc& desc, std::uint32_t materialIndex, RenderMaterialGeneration& output)
{
	MaterialData material = MaterialData::FromDesc(desc);
	material.gpuHandle = MaterialGpuHandle{.Index = materialIndex, .Generation = output.GetGeneration()};

	const auto textures = ResolveMaterialTextures(m_textureCache, desc);
	ValidateMaterialTextures(textures, materialIndex);
	material.shaderData.TextureFlags |= ResolveNormalTextureFlags(textures[MaterialTextureSlots::Normal]);

	auto textureBindingSet = BuildMaterialTextureBindings(m_renderHardwareInterface.GetDescriptorService(), textures, output.m_textureTable, material);
	output.m_rasterTextureTables.push_back(std::move(textureBindingSet));
	output.m_materials.push_back(material);
}

void MaterialCache::BuildMaterialBindings(const RenderMaterialTable& materials, RenderMaterialGeneration& output)
{
	const RendererTexture* tableAnchor = m_textureCache.ResolveTextureReferenceOrSemanticDefault(nullptr, DefaultTexture::White);
	if (tableAnchor == nullptr)
	{
		Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "Material texture table anchor was not loaded.");
	}
	output.m_textureTable.GetOrAddTextureIndex(tableAnchor->ShaderResourceView);

	if (!materials.Values.empty())
	{
		output.m_materials.reserve(materials.Values.size());
		output.m_rasterTextureTables.reserve(materials.Values.size());
		for (std::uint32_t materialIndex = 0u; materialIndex < static_cast<std::uint32_t>(materials.Values.size()); ++materialIndex)
		{
			BuildMaterial(materials.Values[materialIndex], materialIndex, output);
		}
	}
	output.m_textureTable.BuildBindingSet(m_renderHardwareInterface);
}

void MaterialCache::UploadMaterialBuffer(RenderMaterialGeneration& output)
{
	std::vector<MaterialShaderData> records;
	records.reserve(output.m_materials.size());
	for (const MaterialData& material : output.m_materials)
	{
		records.push_back(material.shaderData);
	}
	if (records.empty())
	{
		records.emplace_back();
	}
	output.m_materialBuffer = OwnedStructuredBuffer::Upload(m_renderHardwareInterface.GetResourceService(), std::span<const MaterialShaderData>{records}, L"SceneMaterials");
	if (!output.m_materialBuffer)
	{
		Diagnostics::Fatal(g_materialCacheLogger, __FILE__, __LINE__, "Scene material buffer upload failed.");
	}
}
