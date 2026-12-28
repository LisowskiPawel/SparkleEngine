// Resamples a color texture at the destination pixel centers with bilinear filtering.

Texture2D<float4> SourceTexture;
SamplerState SamplerLinearClamp;
RWTexture2D<float4> DestinationTexture;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 extent;
	DestinationTexture.GetDimensions(extent.x, extent.y);
	const uint2 pixel = dispatchThreadId.xy;
	const bool bOutsideExtent = any(pixel >= extent);
	if (bOutsideExtent)
	{
		return;
	}

	const float2 uv = (float2(pixel) + 0.5f) / float2(extent);
	DestinationTexture[pixel] = SourceTexture.SampleLevel(SamplerLinearClamp, uv, 0.0f);
}
