// Sums emission, direct and indirect lighting into the scene colour of every surface pixel.

#include "/Engine/Passes/GBuffer/SceneDepthEncoding.hlsli"

RWTexture2D<float4> SceneColor;
Texture2D DirectDiffuse;
Texture2D DirectSpecular;
Texture2D DirectSubsurface;
Texture2D IndirectDiffuse;
Texture2D IndirectSpecular;

Texture2D GBufferDeviceZ;
Texture2D GBufferEmissive;

[numthreads(8, 8, 1)] void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const bool bIsSkyDeviceZ = SceneDepthEncoding::IsSkyDeviceZ(GBufferDeviceZ[pixelCoord].r);
	if (bIsSkyDeviceZ)
	{
		return;
	}

	float3 radiance = GBufferEmissive[pixelCoord].rgb;
	radiance += DirectDiffuse[pixelCoord].rgb + DirectSpecular[pixelCoord].rgb + DirectSubsurface[pixelCoord].rgb;
	radiance += IndirectDiffuse[pixelCoord].rgb + IndirectSpecular[pixelCoord].rgb;
	SceneColor[pixelCoord] = float4(radiance, 1.0f);
}
