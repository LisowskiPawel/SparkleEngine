// Encodes display-linear colour with the sRGB transfer function for presentation.

#include "/Engine/Common/Color.hlsli"

Texture2D DisplayLinearColor;
RWTexture2D<float4> EncodedColor;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const float4 displayLinear = DisplayLinearColor[pixelCoord];
	EncodedColor[pixelCoord] = float4(CommonColor::EncodeSrgb(displayLinear.rgb), saturate(displayLinear.a));
}
