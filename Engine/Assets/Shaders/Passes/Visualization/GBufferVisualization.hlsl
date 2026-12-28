// Shows one G-buffer property as the scene colour for the debug view modes.

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Math.hlsli"
#include "/Engine/Passes/GBuffer/GBufferDirections.hlsli"
#include "/Engine/Resources/RenderViewModeConstants.hlsli"
#include "/Engine/Resources/ViewUniformData.hlsli"

RWTexture2D<float4> SceneColor;
Texture2D GBufferBaseColor;
Texture2D GBufferWorldPixelNormal;
Texture2D GBufferWorldVertexNormal;
Texture2D GBufferMaterial;
Texture2D GBufferEmissive;
Texture2D GBufferSubsurface;

// Zero is a valid octahedral coordinate. The cleared pixel normal distinguishes sky from a surface.
float3 VisualizeWorldDirection(uint2 pixelCoord, float3 worldDirection)
{
	const bool bSurface = any(GBufferWorldPixelNormal[pixelCoord].xyz != 0.0f);
	const float3 color = bSurface ? worldDirection * 0.5f + 0.5f : 0.0f.xxx;
	return color;
}

// Emission spans 1 to 1000 cd/m2 and more, so its strength shows on a log2 scale from 0 to 1 with the hue kept (Khronos
// glTF Sample Renderer, pbr.frag).
float3 VisualizeEmission(float3 radiance)
{
	const float greenBlueMax = max(radiance.g, radiance.b);
	const float strongest = max(radiance.r, greenBlueMax);
	const float strength = saturate(log2(1.0f + strongest * LUMINOUS_EFFICACY) / 10.0f);
	const float3 visualizeEmission = strongest > 0.0f ? radiance / strongest * strength : 0.0f.xxx;
	return visualizeEmission;
}

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (any(pixelCoord >= uint2(ViewportSize)))
	{
		return;
	}

	float3 outputColor;
	switch (RenderViewModeIndex)
	{
		case (uint) RenderViewMode::GBufferDiffuse:
			outputColor = saturate(GBufferBaseColor[pixelCoord].rgb);
			break;
		case (uint) RenderViewMode::GBufferWorldPixelNormal:
		{
			const float3 worldPixelNormal = SafeNormalize(GBufferWorldPixelNormal[pixelCoord].xyz);
			outputColor = VisualizeWorldDirection(pixelCoord, worldPixelNormal);
		}
		break;
		case (uint) RenderViewMode::GBufferWorldVertexNormal:
		{
			const float3 worldVertexNormal = GBufferDirections::UnpackWorldVertexNormal(GBufferWorldVertexNormal[pixelCoord]);
			outputColor = VisualizeWorldDirection(pixelCoord, worldVertexNormal);
		}
		break;
		case (uint) RenderViewMode::GBufferWorldTangent:
		{
			const uint packed = uint(GBufferEmissive[pixelCoord].a);
			const float3 worldTangent = GBufferDirections::UnpackWorldTangent(packed);
			outputColor = VisualizeWorldDirection(pixelCoord, worldTangent);
		}
		break;
		case (uint) RenderViewMode::GBufferRoughness:
			outputColor = saturate(GBufferWorldPixelNormal[pixelCoord].www);
			break;
		case (uint) RenderViewMode::GBufferMetallic:
			outputColor = saturate(GBufferMaterial[pixelCoord].rrr);
			break;
		case (uint) RenderViewMode::GBufferEmissive:
		{
			const float3 emission = max(GBufferEmissive[pixelCoord].rgb, 0.0f);
			outputColor = VisualizeEmission(emission);
		}
		break;
		case (uint) RenderViewMode::GBufferAmbientOcclusion:
			outputColor = saturate(GBufferMaterial[pixelCoord].ggg);
			break;
		case (uint) RenderViewMode::GBufferSubsurfaceColor:
			outputColor = saturate(GBufferSubsurface[pixelCoord].rgb);
			break;
		case (uint) RenderViewMode::GBufferSubsurfaceStrength:
			outputColor = saturate(GBufferSubsurface[pixelCoord].aaa);
			break;
		default:
			return;
	}

	SceneColor[pixelCoord] = float4(outputColor, 1.0f);
}
