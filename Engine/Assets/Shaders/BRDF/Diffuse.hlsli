#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Math.hlsli"

namespace BRDF
{
	namespace Diffuse
	{
		float3 Lambert(float3 albedo)
		{
			return albedo * INV_PI;
		}

		float3 Burley(float3 albedo, float roughness, float NoV, float NoL, float LoH)
		{
			const float f90 = 0.5f + 2.0f * roughness * LoH * LoH;
			const float lightScatter = 1.0f + (f90 - 1.0f) * Pow5(1.0f - NoL);
			const float viewScatter = 1.0f + (f90 - 1.0f) * Pow5(1.0f - NoV);
			return albedo * INV_PI * lightScatter * viewScatter;
		}

		float3 Frostbite(float3 albedo, float roughness, float NoV, float NoL, float LoH)
		{
			const float f90 = 0.5f * roughness + 2.0f * roughness * LoH * LoH;
			const float energyFactor = lerp(1.0f, 1.0f / 1.51f, roughness);
			const float lightScatter = 1.0f + (f90 - 1.0f) * Pow5(1.0f - NoL);
			const float viewScatter = 1.0f + (f90 - 1.0f) * Pow5(1.0f - NoV);
			return albedo * INV_PI * lightScatter * viewScatter * energyFactor;
		}

		float3 Chan(float3 albedo, float roughness, float NoV, float NoL, float LoH, float NoH)
		{
			const float f90 = 0.5f + 2.0f * roughness * LoH * LoH;
			const float lightFresnel = 1.0f + (f90 - 1.0f) * Pow5(1.0f - NoL);
			const float viewFresnel = 1.0f + (f90 - 1.0f) * Pow5(1.0f - NoV);
			const float diffuseScatter = lerp(1.0f, f90, lightFresnel) * lerp(1.0f, f90, viewFresnel);

			const float subsurfaceF90 = roughness * LoH * LoH;
			const float subsurfaceScatter = lerp(1.0f, subsurfaceF90, lightFresnel) * lerp(1.0f, subsurfaceF90, viewFresnel);
			const float subsurface = 1.25f * (subsurfaceScatter * (1.0f / max(NoL + NoV, EPSILON) - 0.5f) + 0.5f);
			return albedo * INV_PI * lerp(diffuseScatter, subsurface, saturate(roughness));
		}
	}
}
