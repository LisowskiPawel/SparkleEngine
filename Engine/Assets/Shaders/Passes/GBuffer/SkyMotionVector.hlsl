// Gives sky pixels the motion vector of a sky that is infinitely distant and can turn.

#include "/Engine/Geometry/ScreenSpace.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"
#include "/Engine/Passes/GBuffer/SceneDepthEncoding.hlsli"

Texture2D<float> GBufferDeviceZ;
RWTexture2D<float2> GBufferMotionVector;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	const bool bIsSkyDeviceZ = SceneDepthEncoding::IsSkyDeviceZ(GBufferDeviceZ[pixelCoord]);
	if (!bIsSkyDeviceZ)
	{
		return;
	}

	// The sky is infinitely distant, so it moves only when the camera or the sky itself turns.
	const float3 viewOffset = PixelToViewPosition(pixelCoord, FarZ, CurrentNdcJitter);
	const float3 worldOffset = mul(viewOffset, (float3x3) ViewToWorldMatrix);

	// SkyTurnRadians is the angle about the up axis since the previous frame, from +X toward +Z.
	const float cosTurn = cos(SkyTurnRadians);
	const float sinTurn = sin(SkyTurnRadians);
	const float2 turn = float2(cosTurn, sinTurn);
	const float rotatedX = dot(worldOffset.xz, turn);
	const float rotatedZ = dot(worldOffset.zx, float2(turn.x, -turn.y));
	const float3 previousWorldOffset = float3(rotatedX, worldOffset.y, rotatedZ);

	const float3 previousViewPosition = mul(previousWorldOffset, (float3x3) PreviousWorldToViewMatrix);
	const float4 previousClipPosition = mul(float4(previousViewPosition, 1.0f), PreviousViewToClipMatrix);
	GBufferMotionVector[pixelCoord] = MotionVectors::Compute(float2(pixelCoord) + 0.5f, previousClipPosition);
}
