#pragma once

#include "FrameGraph/Pipeline/PipelineState.h"
#include "FrameGraph/Pipeline/RayTracingPipelineState.h"
#include "RHI/Public/Commands/RhiQueue.h"

#include <memory>
#include <string_view>
#include <vector>

struct RhiGraphicsPipelineDesc;
class RhiDeviceResources;
class DynamicRhi;

namespace RenderPassRuntimeStorage
{
	struct ShaderGeneration;
}

class PipelineStateCache final
{
public:
	explicit PipelineStateCache(RhiDeviceResources& deviceResources);
	~PipelineStateCache() noexcept;

	PipelineStateCache(const PipelineStateCache&) = delete;
	PipelineStateCache& operator=(const PipelineStateCache&) = delete;
	PipelineStateCache(PipelineStateCache&&) = delete;
	PipelineStateCache& operator=(PipelineStateCache&&) = delete;
	std::uint64_t GetShaderGeneration() const noexcept;

	void ReloadShaders();
	void PollRetiredGenerations() noexcept;

	PipelineState GetOrCreateComputePipeline(const ShaderRegistrationDesc& registration) const noexcept;
	PipelineState GetOrCreateGraphicsPipeline(const ShaderRegistrationDesc& vertex, const ShaderRegistrationDesc& pixel, const RhiGraphicsPipelineDesc& state) const noexcept;
	const RayTracingPipelineState& GetOrCreateRayTracingPipeline(const RayTracingPipelineInitializer& composition) const noexcept;

private:
	struct RetiredShaderRuntimeGeneration final
	{
		RhiSubmissionState LastUse;
		std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> Runtime;
	};

	std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> OpenGeneration(std::uint64_t generation) const;
	std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> CreateReplacementGeneration(std::uint64_t generation) const;
	void ActivateGeneration(std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> replacement);
	static void ValidateGenerationContracts(const RenderPassRuntimeStorage::ShaderGeneration& generation);
	[[noreturn]] void HandleRuntimeCreationFailure(std::string_view errorMessage) const;

	RhiDeviceResources& m_deviceResources;
	DynamicRhi& m_rhi;
	mutable std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> m_activeGeneration;
	std::vector<RetiredShaderRuntimeGeneration> m_retiredGenerations;
};
