#ifndef SPARKLE_GBUFFER_PACKING_HLSLI
#define SPARKLE_GBUFFER_PACKING_HLSLI

#include "/Engine/Common/Math.hlsli"
#include "/Engine/Material/MaterialAlpha.hlsli"

namespace GBufferPacking
{
	float4 PackBaseColor(float3 baseColor, float alpha, uint alphaMode)
	{
		return float4(baseColor, alphaMode == MaterialAlpha::Blend ? alpha : 1.0f);
	}

	float4 PackWorldNormal(float3 normalWorld)
	{
		return float4(SafeNormalize(normalWorld), 0.0f);
	}

	float4 PackWorldTangent(float3 tangentWorld)
	{
		return float4(SafeNormalize(tangentWorld), 1.0f);
	}

	float4 PackMaterial(float metallic, float roughness, float ambientOcclusion, float dielectricF0)
	{
		const float4 material = float4(metallic, roughness, ambientOcclusion, dielectricF0);
		return saturate(material);
	}

	float4 PackEmissive(float3 emissive)
	{
		return float4(emissive, 0.0f);
	}

	float4 PackSubsurface(float3 subsurfaceColor, float subsurfaceStrength)
	{
		return saturate(float4(subsurfaceColor, subsurfaceStrength));
	}

	static const float4 SkyBaseColor = float4(0.0f.xxx, 1.0f);
	static const float4 SkyWorldNormal = float4(0.0f, 0.0f, 1.0f, 0.0f);
	static const float4 SkyMaterial = float4(0.0f, 1.0f, 1.0f, 0.04f);
}

#endif
