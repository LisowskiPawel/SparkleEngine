#pragma once

#include "/Engine/BRDF/BxDFContext.hlsli"
#include "/Engine/BRDF/Distribution.hlsli"
#include "/Engine/BRDF/Geometry.hlsli"

namespace BRDF
{
	namespace Specular
	{
		float3 GGX(BxDFContext context, float roughness, float3 fresnel)
		{
			const float alpha = roughness * roughness;

			const float distribution = Distribution::GGX(context.Normal, context.HalfVector, alpha);
			const float visibility = Geometry::Vis_SmithJoint(context.NoV, context.NoL, alpha);

			return distribution * fresnel * visibility;
		}
	}
}
