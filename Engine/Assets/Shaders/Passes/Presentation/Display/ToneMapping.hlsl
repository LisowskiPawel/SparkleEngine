// Applies exposure and the tone curve to the scene colour.

#include "/Engine/Display/ToneMapping.hlsli"

Texture2D SceneColor;
Texture2D ExposureTexture;
RWTexture2D<float4> ToneMappedColor;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const float4 sceneColor = SceneColor[pixelCoord];
	const float exposure = ExposureTexture[uint2(0u, 0u)].r / PreExposure;
	const float3 displayLinear = ToneMapping::ApplyToneMapper(sceneColor.rgb * exposure, ToneMapper);
	const float alpha = saturate(sceneColor.a);
	ToneMappedColor[pixelCoord] = float4(displayLinear, alpha);
}
