#pragma once

#include "RHI/Public/Pipeline/RhiPipelineDesc.h"

class RenderBindingLayout;
class RenderPipeline;

struct RasterPassRuntime
{
	const RenderBindingLayout& BindingLayout;
	const RenderPipeline& Pipeline;
};

struct ComputePassPipelineRuntime
{
	const RenderBindingLayout& BindingLayout;
	const RenderPipeline& Pipeline;
};
