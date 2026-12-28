// The render viewport's size, the view mode being displayed and the texture detail the output resolution asks for.

#pragma once

cbuffer View
{
	float2 ViewportSize;
	float2 ViewportSizeInv;
	uint RenderViewModeIndex;
	float TextureMipBias;
};
