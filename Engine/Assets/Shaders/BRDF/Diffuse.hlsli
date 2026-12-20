#pragma once

#include "/Engine/Common/Constants.hlsli"

namespace BRDF
{
	namespace Diffuse
	{
		float3 Lambert(float3 albedo)
		{
			return albedo * INV_PI;
		}
	}
}
