#pragma once

#include "FrameGraph/Pipeline/RayTracingPipelineInitializer.h"
#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayout.h"
#include "RHI/Public/Shaders/ResolvedShader.h"

#include <cstdint>
#include <memory>

class CookedShaderLibrary;
class GlobalShaderMap;
class RhiBindingLayout;
class DynamicRhi;

// Native ray-tracing pipeline and shader table for one composition in one shader generation.
class RayTracingPipelineState final
{
public:
	RayTracingPipelineState(
		DynamicRhi& rhi,
		const GlobalShaderMap& map,
		const CookedShaderLibrary& library,
		ShaderTarget target,
		std::uint64_t generation,
		const RayTracingPipelineInitializer& composition);

	const RhiBindingLayout& GetBindingLayout() const noexcept { return *m_bindingLayout; }

	const RhiRayTracingPipeline& GetPipeline() const noexcept { return *m_pipeline; }

	const RhiRayTracingShaderTable& GetShaderTable() const noexcept { return *m_shaderTable; }

private:
	void CreatePipeline(
		DynamicRhi& rhi,
		const GlobalShaderMap& map,
		const CookedShaderLibrary& library,
		ShaderTarget target,
		std::uint64_t generation,
		const RayTracingPipelineInitializer& composition);
	void CreateShaderTable(DynamicRhi& rhi, std::uint64_t generation, const RayTracingPipelineInitializer& composition);

	// The binding layout borrows the parameter layout.
	ShaderParameterLayout m_parameterLayout;
	std::unique_ptr<RhiBindingLayout> m_bindingLayout;
	std::unique_ptr<RhiRayTracingPipeline> m_pipeline;
	std::unique_ptr<RhiRayTracingShaderTable> m_shaderTable;
};
