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

float3 VisualizeWorldDirection(float3 directionWorld)
{
	return SafeNormalize(directionWorld) * 0.5f + 0.5f;
}

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const float4 baseColor = GBufferBaseColor[pixelCoord];
	float3 outputColor;
	switch (RenderViewModeIndex)
	{
		case (uint) RenderViewMode::GBufferDiffuse:
			outputColor = saturate(baseColor.rgb);
			break;

		case (uint) RenderViewMode::GBufferWorldNormal:
			outputColor = VisualizeWorldDirection(GBufferWorldNormal[pixelCoord].xyz);
			break;
		case (uint) RenderViewMode::GBufferWorldTangent:
		{
			const float4 tangent = GBufferWorldTangent[pixelCoord];
			outputColor = tangent.w > 0.0f ? VisualizeWorldDirection(tangent.xyz) : 0.0f.xxx;
			break;
		}

		case (uint) RenderViewMode::GBufferRoughness:
			outputColor = saturate(GBufferMaterial[pixelCoord].g).xxx;
			break;

		case (uint) RenderViewMode::GBufferMetallic:
			outputColor = saturate(GBufferMaterial[pixelCoord].r).xxx;
			break;

		case (uint) RenderViewMode::GBufferEmissive:
			outputColor = max(GBufferEmissive[pixelCoord].rgb, 0.0f);
			break;

		case (uint) RenderViewMode::GBufferAmbientOcclusion:
			outputColor = saturate(GBufferMaterial[pixelCoord].b).xxx;
			break;

		case (uint) RenderViewMode::GBufferSubsurfaceColor:
			outputColor = saturate(GBufferSubsurface[pixelCoord].rgb);
			break;

		case (uint) RenderViewMode::GBufferSubsurfaceStrength:
			outputColor = saturate(GBufferSubsurface[pixelCoord].a).xxx;
			break;
		default:
			return;
	}

	SceneColor[pixelCoord] = float4(outputColor, baseColor.a);
}
