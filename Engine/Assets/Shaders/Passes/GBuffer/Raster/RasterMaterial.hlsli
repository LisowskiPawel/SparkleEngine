#pragma once

#include "/Engine/Resources/MaterialShaderData.hlsli"
#include "/Engine/Resources/Samplers.hlsli"

#include "/Engine/Geometry/Basis.hlsli"
#include "/Engine/Geometry/PixelInput.hlsli"
#include "/Engine/Material/MaterialAlpha.hlsli"
#include "/Engine/Material/MaterialSurface.hlsli"
#include "/Engine/Material/MaterialTextureSlots.hlsli"

Texture2D TextureBaseColor;
Texture2D TextureNormal;
Texture2D TextureRoughness;
Texture2D TextureMetallic;
Texture2D TextureOcclusion;
Texture2D TextureEmissive;
Texture2D TextureSubsurfaceColor;
Texture2D TextureSubsurfaceStrength;

namespace RasterMaterial
{
	void ApplyAlphaMode(MaterialShaderData material, float alpha)
	{
		if (material.AlphaMode == MaterialAlpha::Mask)
		{
			clip(alpha - material.AlphaCutoff);
		}
	}

	float4 SampleTexture(MaterialShaderData material, Texture2D texture, uint slot, float2 uv)
	{
		if (!MaterialTextures::HasTexture(material.TextureFlags, slot))
		{
			return 1.0f.xxxx;
		}
		const MaterialTextureMappingData mapping = material.TextureMappings[slot];
		const float2 mappedUv = MaterialTextures::TransformUv(uv, mapping);
		return texture.Sample(SamplerAniso16xWrap, mappedUv);
	}

	MaterialSurfaceSample Sample(MaterialShaderData material, float2 uv)
	{
		using namespace MaterialTextures;
		float4 texels[TextureSlotCount];
		texels[TextureSlotBaseColor] = SampleTexture(material, TextureBaseColor, TextureSlotBaseColor, uv);
		const float4 baseColor = texels[TextureSlotBaseColor] * material.BaseColor;
		ApplyAlphaMode(material, baseColor.a);

		const bool bEvaluateEmissive = EmissiveEnabled != 0u;
		texels[TextureSlotNormal] = SampleTexture(material, TextureNormal, TextureSlotNormal, uv);
		texels[TextureSlotRoughness] = SampleTexture(material, TextureRoughness, TextureSlotRoughness, uv);
		texels[TextureSlotMetallic] = SampleTexture(material, TextureMetallic, TextureSlotMetallic, uv);
		texels[TextureSlotOcclusion] = SampleTexture(material, TextureOcclusion, TextureSlotOcclusion, uv);
		texels[TextureSlotEmissive] = bEvaluateEmissive ? SampleTexture(material, TextureEmissive, TextureSlotEmissive, uv) : 1.0f.xxxx;
		texels[TextureSlotSubsurfaceColor] = SampleTexture(material, TextureSubsurfaceColor, TextureSlotSubsurfaceColor, uv);
		texels[TextureSlotSubsurfaceStrength] = SampleTexture(material, TextureSubsurfaceStrength, TextureSlotSubsurfaceStrength, uv);
		return EvaluateSurface(material, baseColor, texels, bEvaluateEmissive);
	}

	float3 ComputeWorldNormal(PS::Input input, float3 normalTangent)
	{
		const float tangentSign = input.TangentWorld.w >= 0.0f ? 1.0f : -1.0f;
		const float3 bitangentWorld = ComputeBitangentFromSign(input.NormalWorld, input.TangentWorld.xyz, tangentSign);
		const float3 normal = TransformTangentNormalToWorld(normalTangent, input.NormalWorld, input.TangentWorld.xyz, bitangentWorld);
		return input.bIsFrontFace ? normal : -normal;
	}
}
