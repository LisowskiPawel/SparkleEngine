// The pipelines the frame's passes run with, created on first use from the cooked shaders and replaced as a whole when shaders reload.

#pragma once

#include "RHI/Public/Commands/RhiQueue.h"

#include <memory>
#include <vector>

class DynamicRhi;
class RayTracingPipelineState;
class RhiBindingLayout;
class RhiDeviceResources;
class RhiPipeline;
class ShaderGeneration;
struct RayTracingPipelineInitializer;
struct RhiGraphicsPipelineDesc;
struct ShaderRegistrationDesc;

struct PipelineState final
{
	const RhiBindingLayout& BindingLayout;
	const RhiPipeline& Pipeline;
};

class PipelineStateCache final
{
public:
	explicit PipelineStateCache(RhiDeviceResources& deviceResources);
	~PipelineStateCache() noexcept;

	PipelineStateCache(const PipelineStateCache&) = delete;
	PipelineStateCache& operator=(const PipelineStateCache&) = delete;
	PipelineStateCache(PipelineStateCache&&) = delete;
	PipelineStateCache& operator=(PipelineStateCache&&) = delete;

	// Throws and keeps the active pipelines when any of them cannot be made from the new shaders.
	void ReloadShaders();
	void PollRetiredGenerations() noexcept;

	// Each throws when the pipeline cannot be created.
	PipelineState GetOrCreateComputePipeline(const ShaderRegistrationDesc& shader);
	PipelineState GetOrCreateGraphicsPipeline(const ShaderRegistrationDesc& vertex, const ShaderRegistrationDesc& pixel, const RhiGraphicsPipelineDesc& state);
	const RayTracingPipelineState& GetOrCreateRayTracingPipeline(const RayTracingPipelineInitializer& initializer);

private:
	// Pipelines of a replaced generation stay alive until the GPU has finished the frames that used them.
	struct RetiredGeneration final
	{
		RhiSubmissionState LastUse;
		std::unique_ptr<ShaderGeneration> Generation;
	};

	RhiDeviceResources& m_deviceResources;
	std::unique_ptr<ShaderGeneration> m_activeGeneration;
	std::vector<RetiredGeneration> m_retiredGenerations;
};
