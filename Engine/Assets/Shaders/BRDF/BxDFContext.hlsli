#pragma once

namespace BRDF
{
	struct BxDFContext
	{
		float3 Normal;
		float3 HalfVector;
		float NoL;
		float NoV;
		float VoH;
	};

	// All directions are unit length and point away from the surface.
	BxDFContext BuildBxDFContext(float3 normal, float3 viewDirection, float3 lightDirection)
	{
		BxDFContext context;
		context.Normal = normal;
		context.HalfVector = normalize(viewDirection + lightDirection);
		context.NoL = saturate(dot(normal, lightDirection));
		context.NoV = saturate(dot(normal, viewDirection));
		context.VoH = saturate(dot(viewDirection, context.HalfVector));
		return context;
	}
}
