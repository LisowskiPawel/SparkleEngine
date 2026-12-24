#include "/Engine/Common/Hash.hlsli"

RWTexture2D<float4> SceneColor;
Texture2D<uint> GBufferInstanceIdentity;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const uint identity = GBufferInstanceIdentity[pixelCoord];
	SceneColor[pixelCoord] = identity == 0u ? 0.0f.xxxx : float4(HashIdColor(identity - 1u, 0u), 1.0f);
}
