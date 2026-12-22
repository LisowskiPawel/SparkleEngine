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

std::vector<std::string_view> RayTracingPipelineRuntime::BuildHitGroupExports(std::span<const RayTracingHitGroupComposition* const> recordGroups)
{
	std::vector<std::string_view> hitGroupExports;
	hitGroupExports.reserve(recordGroups.size());
	for (const RayTracingHitGroupComposition* group : recordGroups)
	{
		if (group == nullptr)
		{
			throw Diagnostics::Error("Ray-tracing shader-table record has no hit-group composition.");
		}

		hitGroupExports.push_back(group->ExportName);
	}
	return hitGroupExports;
}

std::unique_ptr<RayTracingShaderTable> RayTracingPipelineRuntime::CreateShaderTable(
    RenderHardwareInterface& renderHardwareInterface,
    const RayTracingPipelineComposition& composition,
    std::span<const RayTracingHitGroupComposition* const> recordGroups) const
{
	if (m_pipeline == nullptr || composition.GetRayGeneration() == 0u)
	{
		throw Diagnostics::Error("Ray-tracing shader-table materialization received an invalid pipeline composition.");
	}
	const ShaderRegistrationDesc& rayGenerationRegistration = GetRegistration(composition.GetRayGeneration());
	const std::string_view rayGenerationExports[]{rayGenerationRegistration.EntryPoint};
	const std::vector<std::string_view> missExports = BuildShaderExports(composition.GetMissShaders());
	const std::vector<std::string_view> hitGroupExports = BuildHitGroupExports(recordGroups);
	std::wstring debugName = Strings::ToWide(rayGenerationRegistration.ShaderName);

	RayTracingShaderTableDesc tableDesc{
	    .Pipeline = m_pipeline.get(),
	    .RayGenerationExports = rayGenerationExports,
	    .MissExports = missExports,
	    .HitGroupExports = hitGroupExports,
	    .Generation = m_generation,
	    .DebugName = debugName.c_str()};

	std::unique_ptr<RayTracingShaderTable> shaderTable = renderHardwareInterface.GetRayTracingService().CreateRayTracingShaderTable(tableDesc);
	if (shaderTable == nullptr)
	{
		throw Diagnostics::Error("Ray-tracing shader-table materialization failed.");
	}
	return shaderTable;
}
