#include "/Engine/Geometry/ScreenSpace.hlsli"
#include "/Engine/Lighting/Sky.hlsli"
#include "/Engine/Passes/GBuffer/SceneDepthUtils.hlsli"

RWTexture2D<float4> SceneColor;
Texture2D SceneDepth;
Texture2D SkyTexture;
SamplerState SamplerLinearNoMipWrapClampClamp;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (SceneDepthUtils::IsSkyDepth(SceneDepth[pixelCoord].r, FarZ))
	{
		const float3 skyRadiance = SampleSkyRadiance(SkyTexture, SamplerLinearNoMipWrapClampClamp, ComputeSkyViewDirectionWorld(pixelCoord));
		SceneColor[pixelCoord] = float4(skyRadiance, 1.0f);
	}
}
