// The tone curves that map exposed scene radiance to display-linear colour.

#pragma once

#include "/Engine/Common/Color.hlsli"

namespace ToneMapping
{
	static const uint ToneMapperReinhard = 0u;
	static const uint ToneMapperAcesApprox = 1u;
	static const uint ToneMapperAcesFilmic = 2u;

	// Reinhard et al. 2002, "Photographic Tone Reproduction for Digital Images", equation 3.
	float3 Reinhard(float3 color)
	{
		const float3 reinhard = color / (color + 1.0f.xxx);
		return reinhard;
	}

	// Narkowicz 2015, "ACES Filmic Tone Mapping Curve". Scaling the input by 0.6 gives the original ACES curve, as the
	// author notes and NVIDIA's Falcor does (ToneMapping.ps.slang, toneMapAces).
	float3 AcesApprox(float3 color)
	{
		color *= 0.6f;
		const float3 numerator = color * (2.51f * color + 0.03f);
		const float3 denominator = color * (2.43f * color + 0.59f) + 0.14f;
		const float3 acesApprox = saturate(numerator / denominator);
		return acesApprox;
	}

	// Stephen Hill's fit of the ACES reference and output transforms (BakingLab, ACES.hlsl: ACESInputMat,
	// RRTAndODTFit, ACESOutputMat).
	float3 AcesFilmic(float3 color)
	{
		const float3x3 acesInputMatrix = float3x3(0.59719f, 0.35458f, 0.04823f, 0.07600f, 0.90834f, 0.01566f, 0.02840f, 0.13383f, 0.83777f);
		const float3x3 acesOutputMatrix = float3x3(1.60475f, -0.53108f, -0.07367f, -0.10208f, 1.10813f, -0.00605f, -0.00327f, -0.07276f, 1.07602f);

		const float3 acesColor = mul(acesInputMatrix, color);
		const float3 numerator = acesColor * (acesColor + 0.0245786f) - 0.000090537f;
		const float3 denominator = acesColor * (0.983729f * acesColor + 0.4329510f) + 0.238081f;
		const float3 displayColor = mul(acesOutputMatrix, numerator / denominator);
		const float3 acesFilmic = saturate(displayColor);
		return acesFilmic;
	}

	float3 ApplyToneMapper(float3 color, uint toneMapper)
	{
		const float3 positiveColor = CommonColor::ClampPositive(color);

		switch (toneMapper)
		{
			case ToneMapperReinhard:
			{
				const float3 applyToneMapper = Reinhard(positiveColor);
				return applyToneMapper;
			}

			case ToneMapperAcesFilmic:
			{
				const float3 applyToneMapper = AcesFilmic(positiveColor);
				return applyToneMapper;
			}

			default:
			{
				const float3 applyToneMapper = AcesApprox(positiveColor);
				return applyToneMapper;
			}
		}
	}
}
