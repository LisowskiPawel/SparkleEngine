#include "/Engine/Passes/PostProcessing/Exposure/ExposureResolve.hlsli"

Texture2D LuminanceMoments;
Texture2D PreviousExposureTexture;
RWTexture2D<float4> ExposureTexture;
RWTexture2D<float4> ExposureHistoryTexture;

[numthreads(1, 1, 1)]
void main()
{
	const uint2 pixelCoord = uint2(0u, 0u);
	const float4 exposurePayload = ResolveExposurePayload(LuminanceMoments[pixelCoord].xy, PreviousExposureTexture[pixelCoord]);
	ExposureTexture[pixelCoord] = exposurePayload;
	ExposureHistoryTexture[pixelCoord] = exposurePayload;
}
