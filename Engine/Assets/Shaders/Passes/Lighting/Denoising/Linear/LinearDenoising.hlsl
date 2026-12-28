// Adds a frame to the mean of all frames that showed the same image.

Texture2D<float4> NoisyColor;
Texture2D<float4> PreviousMeanColor;
RWTexture2D<float4> MeanColor;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	float4 mean = NoisyColor[pixelCoord];
	// The first frame has no mean before it, only a stand-in with undefined contents.
	if (FrameWeight < 1.0f)
	{
		mean = lerp(PreviousMeanColor[pixelCoord], mean, FrameWeight);
	}
	MeanColor[pixelCoord] = mean;
}
