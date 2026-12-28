// The native ray-tracing pipeline and shader table of one shader composition in one shader generation.

#pragma once

#include "FrameGraph/Pipeline/RayTracingPipelineInitializer.h"
#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"

#include <cstdint>
#include <memory>

class DynamicRhi;
class LoadedShaders;
class RhiBindingLayout;

class RayTracingPipelineState final
{
public:
	RayTracingPipelineState(DynamicRhi& dynamicRhi, const LoadedShaders& shaders, std::uint64_t generation, const RayTracingPipelineInitializer& initializer);
	~RayTracingPipelineState();

	RayTracingPipelineState(const RayTracingPipelineState&) = delete;
	RayTracingPipelineState& operator=(const RayTracingPipelineState&) = delete;
	RayTracingPipelineState(RayTracingPipelineState&&) = delete;
	RayTracingPipelineState& operator=(RayTracingPipelineState&&) = delete;

	const RayTracingPipelineInitializer& GetInitializer() const noexcept { return m_initializer; }

	const RhiBindingLayout& GetBindingLayout() const noexcept { return *m_bindingLayout; }

	const RhiRayTracingPipeline& GetPipeline() const noexcept { return *m_pipeline; }

	const RhiRayTracingShaderTable& GetShaderTable() const noexcept { return *m_shaderTable; }

private:
	void CreatePipeline(DynamicRhi& dynamicRhi, const LoadedShaders& loadedShaders, std::uint64_t generation);
	void CreateShaderTable(DynamicRhi& dynamicRhi, std::uint64_t generation);

	RayTracingPipelineInitializer m_initializer;
	std::unique_ptr<RhiBindingLayout> m_bindingLayout;
	std::unique_ptr<RhiRayTracingPipeline> m_pipeline;
	std::unique_ptr<RhiRayTracingShaderTable> m_shaderTable;
};
