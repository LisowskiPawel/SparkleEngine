#include "/Engine/Resources/ViewUniformData.hlsli"

RWTexture2D<float4> SceneColor;

#include "/Engine/Resources/RenderViewModeConstants.hlsli"
#include "/Engine/Common/Math.hlsli"

Texture2D GBufferBaseColor;
Texture2D GBufferWorldNormal;
Texture2D GBufferWorldTangent;
Texture2D GBufferMaterial;
Texture2D GBufferEmissive;
Texture2D GBufferSubsurface;

float3 VisualizeScalar(float value)
{
	return saturate(value).xxx;
}

float3 VisualizeWorldDirection(float3 directionWorld)
{
	return SafeNormalize(directionWorld) * 0.5f + 0.5f;
}

bool TryVisualizeGBuffer(int3 pixel, float3 baseColor, out float3 outputColor)
{
	outputColor = 0.0f;

	switch (RenderViewModeIndex)
	{
		case uint(RenderViewMode::GBufferDiffuse):
			outputColor = saturate(baseColor);
			break;

		case uint(RenderViewMode::GBufferWorldNormal):
		{
			const float3 normalWorld = GBufferWorldNormal.Load(pixel).xyz;
			outputColor = VisualizeWorldDirection(normalWorld);
			break;
		}
		case uint(RenderViewMode::GBufferWorldTangent):
		{
			const float4 tangent = GBufferWorldTangent.Load(pixel);
			outputColor = tangent.w > 0.0f ? VisualizeWorldDirection(tangent.xyz) : 0.0f.xxx;
			break;
		}

		case uint(RenderViewMode::GBufferRoughness):
		{
			const float roughness = GBufferMaterial.Load(pixel).g;
			outputColor = VisualizeScalar(roughness);
			break;
		}

		case uint(RenderViewMode::GBufferMetallic):
		{
			const float metallic = GBufferMaterial.Load(pixel).r;
			outputColor = VisualizeScalar(metallic);
			break;
		}

		case uint(RenderViewMode::GBufferEmissive):
		{
			const float3 emissive = GBufferEmissive.Load(pixel).rgb;
			outputColor = max(emissive, 0.0f);
			break;
		}

		case uint(RenderViewMode::GBufferAmbientOcclusion):
		{
			const float ambientOcclusion = GBufferMaterial.Load(pixel).b;
			outputColor = VisualizeScalar(ambientOcclusion);
			break;
		}

		case uint(RenderViewMode::GBufferSubsurfaceColor):
		{
			const float3 subsurfaceColor = GBufferSubsurface.Load(pixel).rgb;
			outputColor = saturate(subsurfaceColor);
			break;
		}

		case uint(RenderViewMode::GBufferSubsurfaceStrength):
		{
			const float subsurfaceStrength = GBufferSubsurface.Load(pixel).a;
			outputColor = VisualizeScalar(subsurfaceStrength);
			break;
		}
		default:
			return false;
	}

	return true;
}

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint width = 0;
	uint height = 0;
	SceneColor.GetDimensions(width, height);

	if (dispatchThreadId.x >= width || dispatchThreadId.y >= height)
	{
		return;
	}

	const uint2 pixelCoord = dispatchThreadId.xy;
	const int3 pixel = int3(pixelCoord, 0);
	const float4 baseColor = GBufferBaseColor.Load(pixel);
	float3 outputColor;
	if (TryVisualizeGBuffer(pixel, baseColor.rgb, outputColor))
	{
		SceneColor[pixelCoord] = float4(outputColor, baseColor.a);
	}
}
