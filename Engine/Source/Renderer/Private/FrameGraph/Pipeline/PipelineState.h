#pragma once

class RhiBindingLayout;
class RhiPipeline;

struct PipelineState
{
	const RhiBindingLayout& BindingLayout;
	const RhiPipeline& Pipeline;
};
