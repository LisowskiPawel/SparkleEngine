// Shows which scene instance covers each pixel by giving every instance its own colour.

#include "/Engine/Common/Random.hlsli"

RWTexture2D<float4> SceneColor;
Texture2D<uint> GBufferInstanceIdentity;

float3 InstanceColor(uint gpuSceneSlot)
{
	const uint word = CommonRandom::Hash(gpuSceneSlot);
	const float3 channels = float3(word & 255u, (word >> 8u) & 255u, (word >> 16u) & 255u) / 255.0f;
	const float3 instanceColor = 0.15f.xxx + 0.85f * channels;
	return instanceColor;
}

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const uint identity = GBufferInstanceIdentity[pixelCoord];
	const bool bMissingIdentity = identity == 0u;
	if (bMissingIdentity)
	{
		SceneColor[pixelCoord] = 0.0f.xxxx;
		return;
	}

	const float3 color = InstanceColor(identity - 1u);
	SceneColor[pixelCoord] = float4(color, 1.0f);
}
