// Moves the exposure toward the metered target and stores it for the next frame.

#include "/Engine/Passes/PostProcessing/Exposure/ExposureResolve.hlsli"

Texture2D<float> AverageLuminance;
Texture2D PreviousExposureTexture;
RWTexture2D<float4> ExposureTexture;
RWTexture2D<float4> ExposureHistoryTexture;

[numthreads(1, 1, 1)]
void main()
{
	const uint2 pixelCoord = uint2(0u, 0u);
	const float4 exposurePayload = ResolveExposurePayload(AverageLuminance[pixelCoord], PreviousExposureTexture[pixelCoord]);
	ExposureTexture[pixelCoord] = exposurePayload;
	ExposureHistoryTexture[pixelCoord] = exposurePayload;
}
