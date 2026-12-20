#pragma once

#include "/Engine/Common/Constants.hlsli"

namespace BRDF
{
	namespace Distribution
	{
		float GGX(float3 normal, float3 halfVector, float alpha)
		{
			if (alpha == 0.0f)
			{
				return 0.0f;
			}

			const float NoH = saturate(dot(normal, halfVector));
			const float3 tangentHalfVector = cross(normal, halfVector);
			const float sinTheta2 = dot(tangentHalfVector, tangentHalfVector);
			const float a2 = alpha * alpha;
			const float denominator = sinTheta2 + a2 * NoH * NoH;
			const float ratio = alpha / denominator;
			return ratio * ratio * INV_PI;
		}
	}
}
