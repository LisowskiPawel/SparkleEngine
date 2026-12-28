// Describes ray-tracing pipelines and owns the shader tables that name their entry points for a dispatch.

#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Math/MathUtils.h"
#include "Memory/GpuMemoryAllocator.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/Shaders/ResolvedShader.h"
#include "Validation/RhiValidation.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <cstring>
#include <format>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingLogger, "RHI.RayTracing");

RhiRayTracingPipeline::RhiRayTracingPipeline(const RhiRayTracingPipelineDesc& desc, const RhiRayTracingCapabilities& capabilities) :
	m_generation(desc.Generation)
{
	RhiValidation::ValidateRayTracingPipelineDesc(desc);
	const bool bPayloadSupported = desc.MaxPayloadSizeInBytes <= capabilities.MaxRayPayloadSizeInBytes;
	const bool bAttributesSupported = desc.MaxAttributeSizeInBytes <= capabilities.MaxRayAttributeSizeInBytes;
	const bool bRecursionSupported = desc.MaxRecursionDepth <= capabilities.MaxTraceRecursionDepth;
	if (!capabilities.bSupportsRayTracingPipeline || !bPayloadSupported || !bAttributesSupported || !bRecursionSupported)
	{
		throw Diagnostics::Error("The device does not support this ray-tracing pipeline.");
	}

	m_recordContracts.reserve(desc.ShaderExports.size() + desc.HitGroups.size());
	for (const RhiRayTracingShaderExportDesc& shaderExport : desc.ShaderExports)
	{
		const GlobalShaderMapEntry& entry = *shaderExport.Shader->Entry;

		m_recordContracts.push_back(RecordContract{.ExportName = std::string(shaderExport.ExportName), .Stage = entry.Stage});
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

static RhiRayTracingShaderTableRegion AppendRegion(
	std::span<const std::string_view> exports,
	const RhiRayTracingPipeline& pipeline,
	const RhiRayTracingCapabilities& capabilities,
	std::vector<std::byte>& bytes)
{
	if (exports.empty())
	{
		return {};
	}

	const std::uint64_t stride = MathUtils::AlignUp(capabilities.ShaderGroupHandleSizeInBytes, capabilities.ShaderTableRecordAlignmentInBytes);
	if (stride > capabilities.MaxShaderTableRecordStrideInBytes)
	{
		throw Diagnostics::Error("Ray-tracing shader-table record exceeds the device's stride limit.");
	}

	const std::uint64_t offset = MathUtils::AlignUp(bytes.size(), capabilities.ShaderTableAlignmentInBytes);
	const std::uint64_t size = stride * exports.size();
	bytes.resize(offset + size);
	std::byte* record = bytes.data() + offset;
	for (const std::string_view exportName : exports)
	{
		const std::span<const std::byte> identifier = pipeline.FindShaderIdentifier(exportName);
		if (identifier.empty())
		{
			throw Diagnostics::Error(std::format("Shader-table export '{}' has no identifier in this pipeline generation.", exportName));
		}
		std::memcpy(record, identifier.data(), identifier.size());
		record += stride;
	}
	return {.OffsetInBytes = offset, .SizeInBytes = size, .StrideInBytes = stride};
}

RhiRayTracingShaderTable::RhiRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc, const RhiRayTracingCapabilities& capabilities, GpuMemoryAllocator& memoryAllocator) :
	m_memoryAllocator(memoryAllocator),
	m_pipeline(desc.Pipeline)
{
	RhiValidation::ValidateRayTracingShaderTableDesc(desc);
	std::vector<std::byte> bytes;
	m_regions.RayGeneration = AppendRegion(desc.RayGenerationExports, *desc.Pipeline, capabilities, bytes);
	m_regions.Miss = AppendRegion(desc.MissExports, *desc.Pipeline, capabilities, bytes);
	m_regions.HitGroup = AppendRegion(desc.HitGroupExports, *desc.Pipeline, capabilities, bytes);
	m_sizeInBytes = bytes.size();

	const std::wstring_view debugName = desc.DebugName != nullptr ? desc.DebugName : L"RHI_RayTracingShaderTable";
	m_buffer = memoryAllocator.CreateHostBuffer(GpuHostBufferKind::ShaderTable, bytes.size(), debugName);
	if (m_buffer == nullptr || !memoryAllocator.WriteBuffer(*m_buffer, 0, bytes))
	{
		throw Diagnostics::Error("Ray-tracing shader-table memory could not be allocated or written.");
	}
}

RhiRayTracingShaderTable::~RhiRayTracingShaderTable() noexcept
{
	m_memoryAllocator.QueueDestroyResource(std::move(m_buffer));
}

RhiResourceHandle RhiRayTracingShaderTable::GetResource() const noexcept
{
	return m_buffer->Handle;
}

RhiGpuVirtualAddress RhiRayTracingShaderTable::GetGpuAddress() const noexcept
{
	return m_memoryAllocator.GetBufferAddress(*m_buffer);
}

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
