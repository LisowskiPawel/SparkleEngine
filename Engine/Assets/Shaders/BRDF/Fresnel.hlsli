#pragma once

#include "/Engine/Common/Math.hlsli"

namespace BRDF
{
	namespace Fresnel
	{
		float3 Schlick(float VoH, float3 F0)
		{
			return F0 + (1.0f - F0) * Pow5(1.0f - VoH);
		}
	}
}
