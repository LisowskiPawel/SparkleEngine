#include "/Engine/Resources/ViewUniformData.hlsli"

RWTexture2D<float4> SceneColor;

#include "/Engine/Resources/RenderViewModeConstants.hlsli"

Texture2D GBufferBaseColor;
Texture2D DirectDiffuse;
Texture2D DirectSpecular;
Texture2D DirectSubsurface;
Texture2D IndirectDiffuse;
Texture2D IndirectSpecular;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint width, height;
	SceneColor.GetDimensions(width, height);
	if (dispatchThreadId.x >= width || dispatchThreadId.y >= height)
	{
		return;
	}

	const uint2 pixelCoord = dispatchThreadId.xy;
	const int3 pixel = int3(pixelCoord, 0);
	float3 outputColor = 0.0f;
	switch (RenderViewModeIndex)
	{
		case (uint)RenderViewMode::DirectDiffuse:
			outputColor = DirectDiffuse.Load(pixel).rgb;
			break;

		case (uint)RenderViewMode::DirectSpecular:
			outputColor = DirectSpecular.Load(pixel).rgb;
			break;

		case (uint)RenderViewMode::DirectSubsurface:
			outputColor = DirectSubsurface.Load(pixel).rgb;
			break;

		case (uint)RenderViewMode::IndirectDiffuse:
			outputColor = IndirectDiffuse.Load(pixel).rgb;
			break;

		case (uint)RenderViewMode::IndirectSpecular:
			outputColor = IndirectSpecular.Load(pixel).rgb;
			break;
	}
	const float alpha = GBufferBaseColor.Load(pixel).a;
	SceneColor[pixelCoord] = float4(max(outputColor, 0.0f), alpha);
}
