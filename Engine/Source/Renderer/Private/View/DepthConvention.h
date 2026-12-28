// The renderer's reversed depth range: the far plane clears to zero and nearer surfaces compare greater.

#pragma once

#include "RHI/Public/Pipeline/RhiPipelineDesc.h"

// View/RenderView.cpp builds the projections that produce this range and SceneDepthEncoding.hlsli converts it back to metres.
namespace DepthConvention
{
	inline constexpr float ClearDepth = 0.0f;
	inline constexpr RhiCompareOp RasterComparison = RhiCompareOp::Greater;
}
