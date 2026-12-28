// Turns a material's constants and sampled texels into the surface properties every lighting path shades with.

#pragma once

#include "/Engine/BRDF/DielectricInterface.hlsli"
#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Math.hlsli"
#include "/Engine/Material/MaterialTextureFlags.hlsli"
#include "/Engine/Material/SurfaceMaterial.hlsli"
#include "/Engine/Resources/MaterialShaderData.hlsli"

struct MaterialSurfaceSample
{
	SurfaceMaterial Material;
	// Radiance the surface emits.
	float3 Emissive;
	float3 NormalTangent;
	float AmbientOcclusion;
};

namespace MaterialTextures
{
	// Two-channel normal maps store X and Y; Z follows from unit length. The scale applies to X and Y only
	// (glTF 2.0, normalTextureInfo.scale).
	float3 DecodeTangentNormal(float3 encodedNormal, float normalScale, uint textureFlags)
	{
		const float2 decodedNormalXY = encodedNormal.xy * 2.0f - 1.0f;
		const bool bRgbNormal = (textureFlags & MaterialTextureFlags::RgbNormal) != 0u;
		const float normalZ = bRgbNormal ? encodedNormal.z * 2.0f - 1.0f : sqrt(saturate(1.0f - dot(decodedNormalXY, decodedNormalXY)));
		return SafeNormalize(float3(decodedNormalXY * normalScale, normalZ));
	}

	float EvaluateOpacity(MaterialShaderData material, float alpha)
	{
		return material.AlphaMode == MaterialAlpha::Blend ? saturate(alpha) : 1.0f;
	}

	float3 EvaluateEmission(MaterialShaderData material, float3 texel)
	{
		return texel * material.EmissiveColor / LUMINOUS_EFFICACY;
	}

	MaterialSurfaceSample EvaluateSurface(MaterialShaderData material, float4 baseColor, float4 texels[TextureSlotCount], bool bEvaluateEmissive)
	{
		const bool bNormalMapped = HasTexture(material.TextureFlags, TextureSlotNormal);
		const float normalScale = material.TextureMappings[TextureSlotNormal].Strength;
		const float occlusionStrength = material.TextureMappings[TextureSlotOcclusion].Strength;

		MaterialSurfaceSample surface;
		surface.Material.BaseColor = saturate(baseColor.rgb);
		surface.Material.Opacity = EvaluateOpacity(material, baseColor.a);
		surface.Material.Roughness = saturate(texels[TextureSlotRoughness].r * material.Roughness);
		surface.Material.Metallic = saturate(texels[TextureSlotMetallic].r * material.Metallic);
		surface.Material.DielectricF0 = saturate(material.F0);
		surface.Material.SubsurfaceColor = saturate(texels[TextureSlotSubsurfaceColor].rgb * material.SubsurfaceColor);
		surface.Material.SubsurfaceStrength = saturate(texels[TextureSlotSubsurfaceStrength].r * material.SubsurfaceStrength);
		surface.Material.Transmission = saturate(texels[TextureSlotTransmission].r * material.Transmission);
		surface.Material.DiffuseTransmission = saturate(material.DiffuseTransmission);
		surface.Material.bRefractive = (material.Flags & MaterialShaderFlags::Refractive) != 0u;
		// Seen from the air outside. Rays that reach the surface another way set their own.
		surface.Material.Eta = rcp(DielectricInterface::IndexOfRefraction(surface.Material.DielectricF0));
		surface.Emissive = bEvaluateEmissive ? EvaluateEmission(material, texels[TextureSlotEmissive].rgb) : 0.0f.xxx;
		surface.NormalTangent = bNormalMapped ? DecodeTangentNormal(texels[TextureSlotNormal].rgb, normalScale, material.TextureFlags) : float3(0.0f, 0.0f, 1.0f);
		surface.AmbientOcclusion = lerp(1.0f, texels[TextureSlotOcclusion].r, occlusionStrength);
		return surface;
	}
}
