#pragma once

#include "/Engine/Material/MaterialNormal.hlsli"
#include "/Engine/Material/SurfaceMaterial.hlsli"
#include "/Engine/Resources/MaterialShaderData.hlsli"

struct MaterialSurfaceSample
{
	SurfaceMaterial Material;
	float Alpha;
	float3 Emissive;
	float3 NormalTangent;
	float AmbientOcclusion;
};

namespace MaterialTextures
{
	MaterialSurfaceSample EvaluateSurface(MaterialShaderData material, float4 baseColor, float4 texels[TextureSlotCount], bool bEvaluateEmissive)
	{
		const bool bNormalMapped = HasTexture(material.TextureFlags, TextureSlotNormal);
		const float normalScale = material.TextureMappings[TextureSlotNormal].Strength;
		const float occlusionStrength = material.TextureMappings[TextureSlotOcclusion].Strength;

		MaterialSurfaceSample surface;
		surface.Material.BaseColor = saturate(baseColor.rgb);
		surface.Material.Roughness = saturate(texels[TextureSlotRoughness].r * material.Roughness);
		surface.Material.Metallic = saturate(texels[TextureSlotMetallic].r * material.Metallic);
		surface.Material.DielectricF0 = saturate(material.F0);
		surface.Material.SubsurfaceColor = saturate(texels[TextureSlotSubsurfaceColor].rgb * material.SubsurfaceColor);
		surface.Material.SubsurfaceStrength = saturate(texels[TextureSlotSubsurfaceStrength].r * material.SubsurfaceStrength);
		surface.Alpha = baseColor.a;
		surface.Emissive = bEvaluateEmissive ? texels[TextureSlotEmissive].rgb * material.EmissiveColor : 0.0f.xxx;
		surface.NormalTangent = bNormalMapped ? DecodeTangentNormal(texels[TextureSlotNormal].rgb, normalScale, material.TextureFlags) : float3(0.0f, 0.0f, 1.0f);
		surface.AmbientOcclusion = lerp(1.0f, texels[TextureSlotOcclusion].r, occlusionStrength);
		return surface;
	}
}
