// Samples a material for a rasterized pixel through its own bound textures and filtered lookups.

#pragma once

#include "/Engine/Material/MaterialSurface.hlsli"
#include "/Engine/Resources/ViewUniformData.hlsli"

// Follows the scene tables of this register space, which a pixel shader that also traces rays reads beside it.
Texture2D RasterMaterialTextures[MaterialTextures::TextureSlotCount] : register(t4101, space1);
SamplerState SamplerAniso16xWrap;

namespace RasterMaterial
{
	// glTF 2.0 alpha coverage: a masked pixel is kept when its alpha reaches the cutoff.
	void ApplyAlphaMode(MaterialShaderData material, float alpha)
	{
		const bool bIsMask = material.AlphaMode == MaterialAlpha::Mask;
		if (bIsMask)
		{
			clip(alpha - material.AlphaCutoff);
		}
	}

	float4 SampleTexture(MaterialShaderData material, uint slot, float2 uv)
	{
		const bool bHasTexture = MaterialTextures::HasTexture(material.TextureFlags, slot);
		if (!bHasTexture)
		{
			return 1.0f.xxxx;
		}

		const MaterialTextureMappingData mapping = material.TextureMappings[slot];
		const float2 mappedUv = MaterialTextures::TransformUv(uv, mapping);
		const float4 result = RasterMaterialTextures[slot].SampleBias(SamplerAniso16xWrap, mappedUv, TextureMipBias);
		return result;
	}

	MaterialSurfaceSample Sample(MaterialShaderData material, float2 uv, float4 vertexColor)
	{
		using namespace MaterialTextures;
		float4 texels[TextureSlotCount];
		texels[TextureSlotBaseColor] = SampleTexture(material, TextureSlotBaseColor, uv);
		const float4 baseColor = texels[TextureSlotBaseColor] * material.BaseColor * vertexColor;
		ApplyAlphaMode(material, baseColor.a);

		const bool bEvaluateEmissive = EmissiveEnabled != 0u;
		[unroll]
		for (uint slot = TextureSlotNormal; slot < TextureSlotCount; ++slot)
		{
			texels[slot] = slot != TextureSlotEmissive ? SampleTexture(material, slot, uv) : 1.0f.xxxx;
		}

		const bool bSampleEmissive = bEvaluateEmissive && HasTexture(material.TextureFlags, TextureSlotEmissive);
		if (bSampleEmissive)
		{
			// A smaller mip mixes a lamp's light into the unlit parts beside it in the texture. Rays read the largest one too.
			const float2 emissiveUv = TransformUv(uv, material.TextureMappings[TextureSlotEmissive]);
			texels[TextureSlotEmissive] = RasterMaterialTextures[TextureSlotEmissive].SampleLevel(SamplerAniso16xWrap, emissiveUv, 0.0f);
		}

		const MaterialSurfaceSample materialSurfaceSample = EvaluateSurface(material, baseColor, texels, bEvaluateEmissive);
		return materialSurfaceSample;
	}
}
