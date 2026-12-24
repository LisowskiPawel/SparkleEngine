Texture2D ScalingInputColor;
SamplerState SamplerLinearClamp;
RWTexture2D<float4> ScalingOutputColor;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 extent;
	ScalingOutputColor.GetDimensions(extent.x, extent.y);
	const uint2 pixelCoord = dispatchThreadId.xy;
	const float2 uv = (float2(pixelCoord) + 0.5f) / float2(extent);
	ScalingOutputColor[pixelCoord] = ScalingInputColor.SampleLevel(SamplerLinearClamp, uv, 0.0f);
}
