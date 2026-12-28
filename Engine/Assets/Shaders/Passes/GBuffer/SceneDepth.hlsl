// Stores the view depth of every pixel in metres, read back from the depth buffer.

#include "/Engine/Passes/GBuffer/SceneDepthEncoding.hlsli"
#include "/Engine/Resources/ViewCameraUniformData.hlsli"

Texture2D<float> GBufferDeviceZ;
RWTexture2D<float> SceneDepth;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	SceneDepth[pixelCoord] = SceneDepthEncoding::LinearizeDeviceZ(GBufferDeviceZ[pixelCoord], ViewToClipMatrix);
}
