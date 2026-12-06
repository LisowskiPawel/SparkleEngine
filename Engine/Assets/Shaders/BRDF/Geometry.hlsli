#pragma once

#include "/Engine/Common/Constants.hlsli"

namespace BRDF
{
	namespace Geometry
	{
		float Smith_HeightCorrelated_GGX(float NoV, float NoL, float alpha)
		{
			const float a2 = alpha * alpha;
			const float GGXV = NoL * sqrt(NoV * NoV * (1.0f - a2) + a2);
			const float GGXL = NoV * sqrt(NoL * NoL * (1.0f - a2) + a2);
			return 0.5f / max(GGXV + GGXL, EPSILON);
		}

		float Smith_HeightCorrelated_GGX_Fast(float NoV, float NoL, float roughness)
		{
			const float GGXV = NoL * lerp(NoV, 1.0f, roughness);
			const float GGXL = NoV * lerp(NoL, 1.0f, roughness);
			return 0.5f / max(GGXV + GGXL, EPSILON);
		}
	}
}
