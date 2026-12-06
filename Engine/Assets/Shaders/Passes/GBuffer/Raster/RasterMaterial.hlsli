#pragma once

#include "/Engine/Resources/MaterialShaderData.hlsli"
#include "/Engine/Resources/Samplers.hlsli"

#include "/Engine/Geometry/Basis.hlsli"
#include "/Engine/Geometry/PixelInput.hlsli"
#include "/Engine/Material/MaterialAlpha.hlsli"
#include "/Engine/Material/MaterialNormal.hlsli"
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

	struct Properties
	{
		float3 BaseColor;
		float3 NormalWorld;
		float Roughness;
		float Metallic;
		float DielectricF0;
		float AmbientOcclusion;

		float3 SubsurfaceColor;
		float SubsurfaceStrength;

		float3 Emissive;
		float Alpha;
		uint AlphaMode;
	};

	float4 SampleTexture(MaterialShaderData material, Texture2D texture, uint slot, float2 uv)
	{
		const MaterialTextureMappingData mapping = material.TextureMappings[slot];
		const float2 mappedUv = MaterialTextures::TransformUv(uv, mapping);
		return texture.Sample(SamplerAniso16xWrap, mappedUv);
	}

	float4 SampleBaseColor(MaterialShaderData material, float2 uv)
	{
		const bool bHasBaseColorTexture = MaterialTextures::HasTexture(material.TextureFlags, MaterialTextures::TextureSlotBaseColor);
		return bHasBaseColorTexture ? SampleTexture(material, TextureBaseColor, MaterialTextures::TextureSlotBaseColor, uv) * material.BaseColor : material.BaseColor;
	}

	float3 SampleNormalTangent(MaterialShaderData material, float2 uv)
	{
		if (!MaterialTextures::HasTexture(material.TextureFlags, MaterialTextures::TextureSlotNormal))
		{
			return float3(0.0f, 0.0f, 1.0f);
		}

		const float3 sampledNormal = SampleTexture(material, TextureNormal, MaterialTextures::TextureSlotNormal, uv).rgb;
		return DecodeTangentNormal(sampledNormal, material.TextureMappings[MaterialTextures::TextureSlotNormal].Strength, material.TextureFlags);
	}

	float SampleRoughness(MaterialShaderData material, float2 uv)
	{
		if (!MaterialTextures::HasTexture(material.TextureFlags, MaterialTextures::TextureSlotRoughness))
		{
			return material.Roughness;
		}

		return SampleTexture(material, TextureRoughness, MaterialTextures::TextureSlotRoughness, uv).r * material.Roughness;
	}

	float3 SampleEmissive(MaterialShaderData material, float2 uv)
	{
		if (EmissiveEnabled == 0u)
		{
			return 0.0f.xxx;
		}
		if (!MaterialTextures::HasTexture(material.TextureFlags, MaterialTextures::TextureSlotEmissive))
		{
			return material.EmissiveColor;
		}

		return SampleTexture(material, TextureEmissive, MaterialTextures::TextureSlotEmissive, uv).rgb * material.EmissiveColor;
	}

	float SampleMetallic(MaterialShaderData material, float2 uv)
	{
		if (!MaterialTextures::HasTexture(material.TextureFlags, MaterialTextures::TextureSlotMetallic))
		{
			return material.Metallic;
		}

		return SampleTexture(material, TextureMetallic, MaterialTextures::TextureSlotMetallic, uv).r * material.Metallic;
	}

	float SampleAmbientOcclusion(MaterialShaderData material, float2 uv)
	{
		if (!MaterialTextures::HasTexture(material.TextureFlags, MaterialTextures::TextureSlotOcclusion))
		{
			return 1.0f;
		}

		const float sampledOcclusion = SampleTexture(material, TextureOcclusion, MaterialTextures::TextureSlotOcclusion, uv).r;
		return lerp(1.0f, sampledOcclusion, material.TextureMappings[MaterialTextures::TextureSlotOcclusion].Strength);
	}

	float3 SampleSubsurfaceColor(MaterialShaderData material, float2 uv)
	{
		if (!MaterialTextures::HasTexture(material.TextureFlags, MaterialTextures::TextureSlotSubsurfaceColor))
		{
			return material.SubsurfaceColor;
		}

		return SampleTexture(material, TextureSubsurfaceColor, MaterialTextures::TextureSlotSubsurfaceColor, uv).rgb * material.SubsurfaceColor;
	}

	float SampleSubsurfaceStrength(MaterialShaderData material, float2 uv)
	{
		if (!MaterialTextures::HasTexture(material.TextureFlags, MaterialTextures::TextureSlotSubsurfaceStrength))
		{
			return material.SubsurfaceStrength;
		}

		return SampleTexture(material, TextureSubsurfaceStrength, MaterialTextures::TextureSlotSubsurfaceStrength, uv).r * material.SubsurfaceStrength;
	}

	Properties Sample(PS::Input input)
	{
		const MaterialShaderData material = SceneMaterials[MaterialSlot];
		Properties properties;
		const float4 baseColor = SampleBaseColor(material, input.TexCoord);
		properties.BaseColor = baseColor.rgb;
		properties.Alpha = baseColor.a;
		properties.AlphaMode = material.AlphaMode;
		ApplyAlphaMode(material, properties.Alpha);

		const float3 normalTangent = SampleNormalTangent(material, input.TexCoord);
		const float tangentSign = input.TangentWorld.w >= 0.0f ? 1.0f : -1.0f;
		const float3 bitangentWorld = ComputeBitangentFromSign(input.NormalWorld, input.TangentWorld.xyz, tangentSign);
		properties.NormalWorld = TransformTangentNormalToWorld(normalTangent, input.NormalWorld, input.TangentWorld.xyz, bitangentWorld);
		if (!input.bIsFrontFace)
		{
			properties.NormalWorld = -properties.NormalWorld;
		}

		properties.Roughness = SampleRoughness(material, input.TexCoord);
		properties.Metallic = SampleMetallic(material, input.TexCoord);
		properties.DielectricF0 = saturate(material.F0);
		properties.AmbientOcclusion = SampleAmbientOcclusion(material, input.TexCoord);
		properties.SubsurfaceColor = SampleSubsurfaceColor(material, input.TexCoord);
		properties.SubsurfaceStrength = SampleSubsurfaceStrength(material, input.TexCoord);
		properties.Emissive = SampleEmissive(material, input.TexCoord);
		return properties;
	}
}
