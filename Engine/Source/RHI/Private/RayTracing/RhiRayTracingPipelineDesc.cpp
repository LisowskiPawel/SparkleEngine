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
	const bool bUnsupportedPayload = !capabilities.bSupportsRayTracingPipeline || !bPayloadSupported;
	const bool bUnsupportedTrace = !bAttributesSupported || !bRecursionSupported;
	const bool bUnsupportedShader = bUnsupportedPayload || bUnsupportedTrace;
	if (bUnsupportedShader)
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
		const bool bExportNameMatches = contract.ExportName == exportName;
		if (bExportNameMatches)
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
	const bool bExportsEmpty = exports.empty();
	if (bExportsEmpty)
	{
		return {};
	}

	const std::uint64_t stride = MathUtils::AlignUp(capabilities.ShaderGroupHandleSizeInBytes, capabilities.ShaderTableRecordAlignmentInBytes);
	const bool bStrideAboveLimit = stride > capabilities.MaxShaderTableRecordStrideInBytes;
	if (bStrideAboveLimit)
	{
		throw Diagnostics::Error("Ray-tracing shader-table record exceeds the device's stride limit.");
	}

	const auto byteCount = bytes.size();
	const std::uint64_t offset = MathUtils::AlignUp(byteCount, capabilities.ShaderTableAlignmentInBytes);
	const std::uint64_t size = stride * exports.size();
	bytes.resize(offset + size);
	std::byte* record = bytes.data() + offset;
	for (const std::string_view exportName : exports)
	{
		const std::span<const std::byte> identifier = pipeline.FindShaderIdentifier(exportName);
		const bool bIdentifierEmpty = identifier.empty();
		if (bIdentifierEmpty)
		{
			const std::string message = std::format("Shader-table export '{}' has no identifier in this pipeline generation.", exportName);
			throw Diagnostics::Error(message);
		}

		auto* const identifierData = identifier.data();
		const auto identifierSize = identifier.size();
		std::memcpy(record, identifierData, identifierSize);
		record += stride;
	}

	RhiRayTracingShaderTableRegion appendRegion = {.OffsetInBytes = offset, .SizeInBytes = size, .StrideInBytes = stride};
	return appendRegion;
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
	const auto byteCount = bytes.size();
	m_buffer = memoryAllocator.CreateHostBuffer(GpuHostBufferKind::ShaderTable, byteCount, debugName);
	const bool bWriteFailed = m_buffer == nullptr || !memoryAllocator.WriteBuffer(*m_buffer, 0, bytes);
	if (bWriteFailed)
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
	auto gpuAddress = m_memoryAllocator.GetBufferAddress(*m_buffer);
	return gpuAddress;
}

void RhiValidation::ValidateTraceRaysDesc(const RhiTraceRaysDesc& desc, RhiQueueType queueType, const RhiRayTracingPipeline* boundPipeline) noexcept
{
	const bool bInvalidQueue = queueType != RhiQueueType::Graphics || desc.ShaderTable == nullptr;
	if (bInvalidQueue)
	{
		Diagnostics::Fatal(g_rayTracingLogger, __FILE__, __LINE__, "TraceRays requires a graphics queue and shader table.");
	}

	const bool bEmptyPlane = desc.Width == 0 || desc.Height == 0;
	const bool bEmptyTexture = bEmptyPlane || desc.Depth == 0;
	if (bEmptyTexture)
	{
		Diagnostics::Fatal(g_rayTracingLogger, __FILE__, __LINE__, "TraceRays dimensions must be nonzero.");
	}

	const bool bBoundPipelineDiffers = boundPipeline != &desc.ShaderTable->GetPipeline();
	if (bBoundPipelineDiffers)
	{
		Diagnostics::Fatal(g_rayTracingLogger, __FILE__, __LINE__, "TraceRays requires the shader table's exact pipeline to be bound first.");
	}
}
