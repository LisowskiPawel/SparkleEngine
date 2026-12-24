#include "/Engine/Geometry/ScreenSpace.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"
#include "/Engine/Passes/GBuffer/SceneDepthUtils.hlsli"

Texture2D<float> GBufferDeviceZ;
RWTexture2D<float2> GBufferMotionVector;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (!SceneDepthUtils::IsSkyDeviceZ(GBufferDeviceZ[pixelCoord]))
	{
		return;
	}

	// The sky is infinitely distant, so only camera rotation moves it.
	const float3 directionWorld = ComputeSkyViewDirectionWorld(pixelCoord);
	const float4 previousDirectionView = mul(float4(directionWorld, 0.0f), PreviousWorldToViewMatrix);
	const float4 previousClipPosition = mul(previousDirectionView, PreviousViewToClipMatrix);
	GBufferMotionVector[pixelCoord] = MotionVectors::Compute(float2(pixelCoord) + 0.5f, previousClipPosition);
}
