#include "PCH.h"

#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"
#include "RHI/Public/Shaders/ResolvedShader.h"
#include "Validation/RhiValidation.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingLogger, "RHI.RayTracing");

RhiRayTracingPipeline::RhiRayTracingPipeline(const RhiRayTracingPipelineDesc& desc) :
	m_generation(desc.Generation)
{
	RhiValidation::ValidateRayTracingPipelineDesc(desc);
	m_recordContracts.reserve(desc.ShaderExports.size() + desc.HitGroups.size());
	for (const RhiRayTracingShaderExportDesc& shaderExport : desc.ShaderExports)
	{
		const GlobalShaderMapEntry& entry = *shaderExport.Shader->Entry;

		m_recordContracts.push_back(
			RecordContract{
				.ExportName = std::string(shaderExport.ExportName),
				.Stage = entry.Stage
			});
	}
	for (const RhiRayTracingHitGroupDesc& hitGroup : desc.HitGroups)
	{
		m_recordContracts.push_back({.ExportName = std::string(hitGroup.ExportName)});
	}
}

RhiRayTracingPipeline::~RhiRayTracingPipeline() noexcept = default;

const RhiRayTracingPipeline::RecordContract* RhiRayTracingPipeline::FindRecordContract(std::string_view exportName) const noexcept
{
	for (const RecordContract& contract : m_recordContracts)
	{
		if (contract.ExportName == exportName)
		{
			return &contract;
		}
	}
	return nullptr;
}

RhiRayTracingShaderTable::RhiRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc) :
	m_pipeline(desc.Pipeline)
{
	RhiValidation::ValidateRayTracingShaderTableDesc(desc);
}

RhiRayTracingShaderTable::~RhiRayTracingShaderTable() noexcept = default;

void RhiValidation::ValidateTraceRaysDesc(const RhiTraceRaysDesc& desc, RhiQueueType queueType, const RhiRayTracingPipeline* boundPipeline) noexcept
{
	if (queueType != RhiQueueType::Graphics || desc.ShaderTable == nullptr)
	{
		Diagnostics::Fatal(g_rayTracingLogger, __FILE__, __LINE__, "TraceRays requires a graphics queue and shader table.");
	}
	if (desc.Width == 0 || desc.Height == 0 || desc.Depth == 0)
	{
		Diagnostics::Fatal(g_rayTracingLogger, __FILE__, __LINE__, "TraceRays dimensions must be nonzero.");
	}
	if (boundPipeline != &desc.ShaderTable->GetPipeline())
	{
		Diagnostics::Fatal(g_rayTracingLogger, __FILE__, __LINE__, "TraceRays requires the shader table's exact pipeline to be bound first.");
	}
}
