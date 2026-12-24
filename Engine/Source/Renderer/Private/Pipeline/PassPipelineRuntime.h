#pragma once

class RenderBindingLayout;
class RenderPipeline;

struct PassPipelineRuntime
{
	const RenderBindingLayout& BindingLayout;
	const RenderPipeline& Pipeline;
};
