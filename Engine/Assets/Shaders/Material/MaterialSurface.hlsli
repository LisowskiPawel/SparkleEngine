// Turns a material's constants and sampled texels into the surface properties every lighting path shades with.

#pragma once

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
	float3 TangentPixelNormal;
	float AmbientOcclusion;
};

namespace MaterialTextures
{
	// Two-channel normal maps store X and Y; Z follows from unit length. The scale applies to X and Y only
	// (glTF 2.0, normalTextureInfo.scale).
	float3 DecodeTangentPixelNormal(float3 encodedTangentPixelNormal, float normalScale, uint textureFlags)
	{
		const float2 tangentPixelNormalXY = encodedTangentPixelNormal.xy * 2.0f - 1.0f;
		const bool bRgbNormal = (textureFlags & MaterialTextureFlags::RgbNormal) != 0u;
		float tangentPixelNormalZ = encodedTangentPixelNormal.z * 2.0f - 1.0f;
		if (!bRgbNormal)
		{
			const float lengthSquared = dot(tangentPixelNormalXY, tangentPixelNormalXY);
			const float remaining = saturate(1.0f - lengthSquared);
			tangentPixelNormalZ = sqrt(remaining);
		}

		const float3 tangentPixelNormal = SafeNormalize(float3(tangentPixelNormalXY * normalScale, tangentPixelNormalZ));
		return tangentPixelNormal;
	}

	float EvaluateOpacity(MaterialShaderData material, float alpha)
	{
		const float opacity = material.AlphaMode == MaterialAlpha::Blend ? alpha : 1.0f;
		return opacity;
	}

	float3 EvaluateEmission(MaterialShaderData material, float3 texel)
	{
		const float3 emission = texel * material.EmissiveColor / LUMINOUS_EFFICACY;
		return emission;
	}

	MaterialSurfaceSample EvaluateSurface(MaterialShaderData material, float4 baseColor, float4 texels[TextureSlotCount], bool bEvaluateEmissive)
	{
		const bool bNormalMapped = HasTexture(material.TextureFlags, TextureSlotNormal);
		const float normalScale = material.TextureMappings[TextureSlotNormal].Strength;
		const float occlusionStrength = material.TextureMappings[TextureSlotOcclusion].Strength;

		MaterialSurfaceSample surface;
		surface.Material.BaseColor = baseColor.rgb;
		surface.Material.Opacity = EvaluateOpacity(material, baseColor.a);
		surface.Material.Roughness = texels[TextureSlotRoughness].r * material.Roughness;
		surface.Material.Metallic = texels[TextureSlotMetallic].r * material.Metallic;
		surface.Material.SetDielectricF0(material.F0);
		surface.Material.SubsurfaceColor = texels[TextureSlotSubsurfaceColor].rgb * material.SubsurfaceColor;
		surface.Material.SubsurfaceStrength = texels[TextureSlotSubsurfaceStrength].r * material.SubsurfaceStrength;
		surface.Material.Transmission = texels[TextureSlotTransmission].r * material.TransmissionFactor;
		surface.Material.bRefractive = (material.Flags & MaterialShaderFlags::Refractive) != 0u;

		surface.Emissive = bEvaluateEmissive ? EvaluateEmission(material, texels[TextureSlotEmissive].rgb) : 0.0f.xxx;
		surface.TangentPixelNormal = bNormalMapped ? DecodeTangentPixelNormal(texels[TextureSlotNormal].rgb, normalScale, material.TextureFlags) : float3(0.0f, 0.0f, 1.0f);
		surface.AmbientOcclusion = lerp(1.0f, texels[TextureSlotOcclusion].r, occlusionStrength);
		return surface;
	}
}
