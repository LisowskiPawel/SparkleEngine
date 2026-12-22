#include "/Engine/Display/Exposure.hlsli"

Texture2D LuminanceMomentsInput;
RWTexture2D<float4> LuminanceMomentsOutput;

namespace ExposureDownsample
{
	float2 LoadMoments(uint2 pixel, bool bSceneColorInput)
	{
		const float4 sampleValue = LuminanceMomentsInput.Load(int3(pixel, 0));
		return bSceneColorInput ? Exposure::BuildLogLuminanceMoment(sampleValue.rgb) : sampleValue.xy;
	}

	void Downsample(uint2 outputPixel, bool bSceneColorInput)
	{
		uint outputWidth = 0u;
		uint outputHeight = 0u;
		LuminanceMomentsOutput.GetDimensions(outputWidth, outputHeight);
		if (outputPixel.x >= outputWidth || outputPixel.y >= outputHeight)
		{
			return;
		}

		uint inputWidth = 0u;
		uint inputHeight = 0u;
		LuminanceMomentsInput.GetDimensions(inputWidth, inputHeight);
		float2 moments = 0.0f.xx;
		[unroll]
		for (uint y = 0u; y < 2u; ++y)
		{
			[unroll]
			for (uint x = 0u; x < 2u; ++x)
			{
				const uint2 pixel = outputPixel * 2u + uint2(x, y);
				if (pixel.x < inputWidth && pixel.y < inputHeight)
				{
					moments += LoadMoments(pixel, bSceneColorInput);
				}
			}
		}

		LuminanceMomentsOutput[outputPixel] = float4(moments, 0.0f, 0.0f);
	}
}

[numthreads(8, 8, 1)]
void DownsampleScene(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	ExposureDownsample::Downsample(dispatchThreadId.xy, true);
}

[numthreads(8, 8, 1)]
void DownsampleMoments(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	ExposureDownsample::Downsample(dispatchThreadId.xy, false);
}
