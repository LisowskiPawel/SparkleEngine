#pragma once

#include "RayTracing/RayTracingPipelineComposition.h"
#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"
#include "RHI/Public/ShaderParameters/PassParameterLayout.h"
#include "RHI/Public/Shaders/ResolvedShader.h"

#include <cstdint>
#include <memory>

class CookedShaderLibrary;
class GlobalShaderMap;
class RenderBindingLayout;
class RenderHardwareInterface;

// Native ray-tracing pipeline and shader table for one composition in one shader generation.
class RayTracingPipelineRuntime final
{
public:
	RayTracingPipelineRuntime(
		RenderHardwareInterface& renderHardwareInterface,
		const GlobalShaderMap& map,
		const CookedShaderLibrary& library,
		ShaderTarget target,
		std::uint64_t generation,
		const RayTracingPipelineComposition& composition);

	const RenderBindingLayout& GetBindingLayout() const noexcept { return *m_bindingLayout; }

	const RayTracingPipeline& GetPipeline() const noexcept { return *m_pipeline; }

	const RayTracingShaderTable& GetShaderTable() const noexcept { return *m_shaderTable; }

private:
	void CreatePipeline(
		RenderHardwareInterface& renderHardwareInterface,
		const GlobalShaderMap& map,
		const CookedShaderLibrary& library,
		ShaderTarget target,
		std::uint64_t generation,
		const RayTracingPipelineComposition& composition);
	void CreateShaderTable(RenderHardwareInterface& renderHardwareInterface, std::uint64_t generation, const RayTracingPipelineComposition& composition);

	// The binding layout borrows the parameter layout.
	PassParameterLayout m_parameterLayout;
	std::unique_ptr<RenderBindingLayout> m_bindingLayout;
	std::unique_ptr<RayTracingPipeline> m_pipeline;
	std::unique_ptr<RayTracingShaderTable> m_shaderTable;
};
