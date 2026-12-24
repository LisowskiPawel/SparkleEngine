#include "/Engine/Resources/ViewCameraUniformData.hlsli"
#include "/Engine/Passes/GBuffer/SceneDepthUtils.hlsli"

Texture2D<float> GBufferDeviceZ;
RWTexture2D<float> SceneDepth;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	SceneDepth[pixelCoord] = SceneDepthUtils::LinearizeDeviceZ(GBufferDeviceZ[pixelCoord], NearZ, FarZ);
}
