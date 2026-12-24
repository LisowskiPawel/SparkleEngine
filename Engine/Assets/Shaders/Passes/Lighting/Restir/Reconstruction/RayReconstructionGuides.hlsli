#pragma once

#include "/Engine/Passes/GBuffer/GBufferUtils.hlsli"

RWTexture2D<float4> RayReconstructionDiffuseAlbedo;
RWTexture2D<float4> RayReconstructionSpecularAlbedo;
RWTexture2D<float> RayReconstructionRoughness;
RWTexture2D<float> RayReconstructionSpecularHitDistance;

namespace RayReconstructionGuides
{
	float3 EnvBRDFApprox2(float3 specularColor, float alpha, float NoV)
	{
		NoV = abs(NoV);

		const float4 X = float4(1.0f, NoV, NoV * NoV, NoV * NoV * NoV);
		const float4 Y = float4(1.0f, alpha, alpha * alpha, alpha * alpha * alpha);
		const float2x2 M1 = float2x2(0.99044f, -1.28514f, 1.29678f, -0.755907f);
		const float3x3 M2 = float3x3(1.0f, 2.92338f, 59.4188f, 20.3225f, -27.0302f, 222.592f, 121.563f, 626.13f, 316.627f);
		const float2x2 M3 = float2x2(0.0365463f, 3.32707f, 9.0632f, -9.04756f);
		const float3x3 M4 = float3x3(1.0f, 3.59685f, -1.36772f, 9.04401f, -16.3174f, 9.22949f, 5.56589f, 19.7886f, -20.2123f);

		const float2 biasNumeratorTerms = mul(M1, X.xy);
		const float3 biasDenominatorTerms = mul(M2, X.xyw);
		const float biasNumerator = dot(biasNumeratorTerms, Y.xy);
		const float biasDenominator = dot(biasDenominatorTerms, Y.xyw);
		float bias = biasNumerator * rcp(biasDenominator);

		const float2 scaleNumeratorTerms = mul(M3, X.xy);
		const float3 scaleDenominatorTerms = mul(M4, X.xzw);
		const float scaleNumerator = dot(scaleNumeratorTerms, Y.xy);
		const float scaleDenominator = dot(scaleDenominatorTerms, Y.xyw);
		const float scale = scaleNumerator * rcp(scaleDenominator);

		bias *= saturate(specularColor.g * 50.0f);
		const float positiveScale = max(0.0f, scale);
		const float positiveBias = max(0.0f, bias);
		return mad(specularColor, positiveScale, positiveBias);
	}

	void WriteSurface(uint2 pixelCoord, GBufferSurface surface)
	{
		const float roughness = surface.Material.Roughness;
		const float3 specularAlbedo = EnvBRDFApprox2(surface.Material.SpecularF0(), roughness * roughness, dot(surface.NormalWorld, surface.ViewDirectionWorld));
		RayReconstructionDiffuseAlbedo[pixelCoord] = float4(surface.Material.DiffuseAlbedo(), 1.0f);
		RayReconstructionSpecularAlbedo[pixelCoord] = float4(specularAlbedo, 1.0f);
		RayReconstructionRoughness[pixelCoord] = roughness;
	}
}
