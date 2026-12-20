#pragma once

#include "/Engine/Material/MaterialNormal.hlsli"
#include "/Engine/Resources/MaterialShaderData.hlsli"

struct MaterialSurfaceSample
{
	float4 BaseColor;
	float3 Emissive;
	float3 NormalTangent;
	float3 SubsurfaceColor;
	float Roughness;
	float Metallic;
	float AmbientOcclusion;
	float SubsurfaceStrength;
};

namespace MaterialTextures
{
	MaterialSurfaceSample EvaluateSurface(MaterialShaderData material, float4 baseColor, float4 texels[TextureSlotCount], bool bEvaluateEmissive)
	{
		const bool bNormalMapped = HasTexture(material.TextureFlags, TextureSlotNormal);
		const bool bOcclusionMapped = HasTexture(material.TextureFlags, TextureSlotOcclusion);
		const float normalScale = material.TextureMappings[TextureSlotNormal].Strength;
		const float occlusionStrength = material.TextureMappings[TextureSlotOcclusion].Strength;

		MaterialSurfaceSample surface;
		surface.BaseColor = baseColor;
		surface.NormalTangent = bNormalMapped ? DecodeTangentNormal(texels[TextureSlotNormal].rgb, normalScale, material.TextureFlags) : float3(0.0f, 0.0f, 1.0f);
		surface.AmbientOcclusion = bOcclusionMapped ? lerp(1.0f, texels[TextureSlotOcclusion].r, occlusionStrength) : 1.0f;
		surface.Roughness = texels[TextureSlotRoughness].r * material.Roughness;
		surface.Metallic = texels[TextureSlotMetallic].r * material.Metallic;
		surface.Emissive = bEvaluateEmissive ? texels[TextureSlotEmissive].rgb * material.EmissiveColor : 0.0f.xxx;
		surface.SubsurfaceColor = texels[TextureSlotSubsurfaceColor].rgb * material.SubsurfaceColor;
		surface.SubsurfaceStrength = texels[TextureSlotSubsurfaceStrength].r * material.SubsurfaceStrength;
		return surface;
	}
}
