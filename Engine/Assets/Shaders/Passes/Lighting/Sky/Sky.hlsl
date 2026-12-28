// Draws the sky into the scene colour of every pixel that no surface covers.

#include "/Engine/Geometry/ScreenSpace.hlsli"
#include "/Engine/Lighting/Sky.hlsli"
#include "/Engine/Passes/GBuffer/SceneDepthEncoding.hlsli"

RWTexture2D<float4> SceneColor;
Texture2D SceneDepth;
Texture2D SkyTexture;
Texture2D SecondSkyTexture;
SamplerState SamplerLinearNoMipWrapClampClamp;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const bool bIsSkyDepth = SceneDepthEncoding::IsSkyDepth(SceneDepth[pixelCoord].r, FarZ);
	if (bIsSkyDepth)
	{
		const float3 directionWorld = ComputePixelRayDirectionWorld(pixelCoord);
		const float3 skyRadiance = SampleSkyRadiance(SkyTexture, SecondSkyTexture, SamplerLinearNoMipWrapClampClamp, directionWorld);
		SceneColor[pixelCoord] = float4(skyRadiance, 1.0f);
	}
}
