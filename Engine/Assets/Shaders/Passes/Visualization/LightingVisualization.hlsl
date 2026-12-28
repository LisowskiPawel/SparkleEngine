// Shows one lighting term as the scene colour for the debug view modes.

#include "/Engine/Resources/RenderViewModeConstants.hlsli"
#include "/Engine/Resources/ViewUniformData.hlsli"

RWTexture2D<float4> SceneColor;
Texture2D DirectDiffuse;
Texture2D DirectSpecular;
Texture2D DirectSubsurface;
Texture2D IndirectDiffuse;
Texture2D IndirectSpecular;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	const uint2 pixelCoord = dispatchThreadId.xy;
	float3 outputColor = 0.0f;
	switch (RenderViewModeIndex)
	{
		case (uint) RenderViewMode::DirectDiffuse:
			outputColor = DirectDiffuse[pixelCoord].rgb;
			break;
		case (uint) RenderViewMode::DirectSpecular:
			outputColor = DirectSpecular[pixelCoord].rgb;
			break;
		case (uint) RenderViewMode::DirectSubsurface:
			outputColor = DirectSubsurface[pixelCoord].rgb;
			break;
		case (uint) RenderViewMode::IndirectDiffuse:
			outputColor = IndirectDiffuse[pixelCoord].rgb;
			break;
		case (uint) RenderViewMode::IndirectSpecular:
			outputColor = IndirectSpecular[pixelCoord].rgb;
			break;
	}

	SceneColor[pixelCoord] = float4(outputColor, 1.0f);
}
