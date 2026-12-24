#include "PCH.h"
#include "RHI/Public/RayTracing/RhiRayTracingService.h"

#include "Pipeline/RayTracingPipelineRuntime.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"

std::vector<std::string_view> RayTracingPipelineRuntime::BuildShaderExports(std::span<const ShaderTypeId> shaderTypes)
{
	std::vector<std::string_view> records;
	records.reserve(shaderTypes.size());
	for (ShaderTypeId shaderType : shaderTypes)
	{
		records.push_back(GetRegistration(shaderType).EntryPoint);
	}
	return records;
}

void RayTracingPipelineRuntime::MaterializeShaderTable(RenderHardwareInterface& renderHardwareInterface, const RayTracingPipelineComposition& composition)
{
	const ShaderRegistrationDesc& rayGenerationRegistration = GetRegistration(composition.GetRayGeneration());
	const std::string_view rayGenerationExports[]{rayGenerationRegistration.EntryPoint};
	const std::vector<std::string_view> missExports = BuildShaderExports(composition.GetMissShaders());
	std::vector<std::string_view> hitGroupExports;
	hitGroupExports.reserve(composition.GetHitGroups().size());
	for (const RayTracingHitGroupComposition& group : composition.GetHitGroups())
	{
		hitGroupExports.push_back(group.ExportName);
	}

	std::wstring debugName = Strings::ToWide(rayGenerationRegistration.ShaderName);

	RayTracingShaderTableDesc tableDesc{
	    .Pipeline = m_pipeline.get(),
	    .RayGenerationExports = rayGenerationExports,
	    .MissExports = missExports,
	    .HitGroupExports = hitGroupExports,
	    .Generation = m_generation,
	    .DebugName = debugName.c_str()};

	m_shaderTable = renderHardwareInterface.GetRayTracingService().CreateRayTracingShaderTable(tableDesc);
	if (!m_shaderTable)
	{
		throw Diagnostics::Error("Ray-tracing shader-table materialization failed.");
	}
}
