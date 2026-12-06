#pragma once

namespace BRDF
{
	struct BxDFContext
	{
		float3 Normal;
		float3 ViewDirection;
		float3 LightDirection;
		float3 HalfVector;

		float NoL;
		float NoV;
		float VoH;
	};

	BxDFContext BuildBxDFContext(float3 normal, float3 viewDirection, float3 lightDirection)
	{
		BxDFContext context;
		context.Normal = normalize(normal);
		context.ViewDirection = normalize(viewDirection);
		context.LightDirection = normalize(lightDirection);
		context.HalfVector = normalize(context.ViewDirection + context.LightDirection);
		context.NoL = saturate(dot(context.Normal, context.LightDirection));
		context.NoV = saturate(dot(context.Normal, context.ViewDirection));
		context.VoH = saturate(dot(context.ViewDirection, context.HalfVector));

		return context;
	}
}
