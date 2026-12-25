#pragma once

class RhiBindingLayout;
class RhiPipeline;

struct PassPipelineRuntime
{
	const RhiBindingLayout& BindingLayout;
	const RhiPipeline& Pipeline;
};
