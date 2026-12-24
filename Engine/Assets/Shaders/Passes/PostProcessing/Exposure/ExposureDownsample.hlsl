#include "/Engine/Display/Exposure.hlsli"

Texture2D LuminanceMomentsInput;
RWTexture2D<float4> LuminanceMomentsOutput;

float2 LoadMoments(uint2 pixel, bool bSceneColorInput)
{
	const float4 sampleValue = LuminanceMomentsInput[pixel];
	if (!bSceneColorInput)
	{
		return sampleValue.xy;
	}

	float luminance;
	const bool bMeasured = Exposure::TryMeasureLuminance(sampleValue.rgb, luminance);
	return bMeasured ? float2(log(max(luminance, Exposure::MinimumMeteredLuminance)), 1.0f) : 0.0f.xx;
}

void Downsample(uint2 outputPixel, bool bSceneColorInput)
{
	uint2 inputExtent;
	LuminanceMomentsInput.GetDimensions(inputExtent.x, inputExtent.y);
	float2 moments = 0.0f.xx;

	[unroll]
	for (uint index = 0u; index < 4u; ++index)
	{
		const uint2 pixel = outputPixel * 2u + uint2(index & 1u, index >> 1u);
		if (all(pixel < inputExtent))
		{
			moments += LoadMoments(pixel, bSceneColorInput);
		}
	}
	LuminanceMomentsOutput[outputPixel] = float4(moments, 0.0f, 0.0f);
}

[numthreads(8, 8, 1)]
void DownsampleScene(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	Downsample(dispatchThreadId.xy, true);
}

[numthreads(8, 8, 1)]
void DownsampleMoments(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	Downsample(dispatchThreadId.xy, false);
}
