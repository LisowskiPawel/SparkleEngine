#pragma once

#include "ShaderData/ViewCameraUniformData.h"
#include "ShaderData/ViewTemporalUniformData.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <sl.h>

struct StreamlineViewConstantsInput final
{
	ViewCameraUniformData Camera = {};
	ViewTemporalUniformData Temporal = {};
	RenderViewportExtent RenderExtent = {};
	bool bMotionVectorsCurrentMinusPrevious = true;
	bool bReversedDeviceDepth = true;
	bool bResetRequested = false;
};

void FillStreamlineViewConstants(sl::Constants& constants, const StreamlineViewConstantsInput& input);
sl::float4x4 ToStreamlineMatrix(const DirectX::XMFLOAT4X4& source);
