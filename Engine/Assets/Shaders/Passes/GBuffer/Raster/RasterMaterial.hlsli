#pragma once

#include "/Engine/Resources/MaterialShaderData.hlsli"
#include "/Engine/Resources/Samplers.hlsli"

#include "/Engine/Geometry/Basis.hlsli"
#include "/Engine/Material/MaterialAlpha.hlsli"
#include "/Engine/Material/MaterialSurface.hlsli"
#include "/Engine/Material/MaterialTextureSlots.hlsli"

Texture2D RasterMaterialTextures[MaterialTextures::TextureSlotCount] : register(t0, space1);

namespace RasterMaterial
{
	void ApplyAlphaMode(MaterialShaderData material, float alpha)
	{
		if (material.AlphaMode == MaterialAlpha::Mask)
		{
			clip(alpha - material.AlphaCutoff);
		}
	}

	float4 SampleTexture(MaterialShaderData material, uint slot, float2 uv)
	{
		if (!MaterialTextures::HasTexture(material.TextureFlags, slot))
		{
			return 1.0f.xxxx;
		}
		const MaterialTextureMappingData mapping = material.TextureMappings[slot];
		const float2 mappedUv = MaterialTextures::TransformUv(uv, mapping);
		return RasterMaterialTextures[slot].Sample(SamplerAniso16xWrap, mappedUv);
	}

	MaterialSurfaceSample Sample(MaterialShaderData material, float2 uv)
	{
		using namespace MaterialTextures;
		float4 texels[TextureSlotCount];
		texels[TextureSlotBaseColor] = SampleTexture(material, TextureSlotBaseColor, uv);
		const float4 baseColor = texels[TextureSlotBaseColor] * material.BaseColor;
		ApplyAlphaMode(material, baseColor.a);

		const bool bEvaluateEmissive = EmissiveEnabled != 0u;
		[unroll]
		for (uint slot = TextureSlotNormal; slot < TextureSlotCount; ++slot)
		{
			const bool bSampleSlot = slot != TextureSlotEmissive || bEvaluateEmissive;
			texels[slot] = bSampleSlot ? SampleTexture(material, slot, uv) : 1.0f.xxxx;
		}
		return EvaluateSurface(material, baseColor, texels, bEvaluateEmissive);
	}
}
