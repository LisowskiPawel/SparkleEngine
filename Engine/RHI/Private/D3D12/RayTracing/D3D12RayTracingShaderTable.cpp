#include "PCH.h"

#include "D3D12/RayTracing/D3D12RayTracingShaderTable.h"

#include "Core/Public/Diagnostics/Error.h"
#include "D3D12/Diagnostics/D3D12Verify.h"
#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Pipeline/D3D12RayTracingPipeline.h"
#include "D3D12/Resources/D3D12ResourceService.h"
#include "RayTracing/RhiRayTracingShaderTablePacking.h"

#include <cstring>
#include <limits>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12ShaderTableLogger, "RHI.D3D12.UploadBuffer");

std::vector<std::byte> D3D12RayTracingShaderTable::CollectShaderIdentifiers(const D3D12RayTracingPipeline& pipeline, std::span<const RhiRayTracingShaderRecord> records)
{
	if (records.size() > std::numeric_limits<std::size_t>::max() / D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES)
	{
		throw Diagnostics::Error("D3D12 shader-table identifier storage overflowed.");
	}
	std::vector<std::byte> identifiers(records.size() * D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES);
	for (std::size_t index = 0; index < records.size(); ++index)
	{
		const RhiRayTracingShaderRecord& record = records[index];
		const void* identifier = pipeline.FindShaderIdentifier(record.ExportName);
		if (identifier == nullptr)
		{
			throw Diagnostics::Error("D3D12 shader-table record references an export absent from its pipeline generation.");
		}
		std::byte* const destination = identifiers.data() + index * D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES;
		std::memcpy(destination, identifier, D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES);
	}
	return identifiers;
}

D3D12RayTracingShaderTable::D3D12RayTracingShaderTable(D3D12Rhi& rhi, D3D12ResourceService& resourceService, const RayTracingShaderTableDesc& desc) :
	RayTracingShaderTable(desc),
	m_resourceService(&resourceService)
{
	const auto* pipeline = dynamic_cast<const D3D12RayTracingPipeline*>(desc.Pipeline);
	if (pipeline == nullptr)
	{
		throw Diagnostics::Error("D3D12 shader-table creation received a foreign pipeline.");
	}

	const RhiRayTracingShaderTablePackingRules packingRules{
		.IdentifierSizeInBytes = D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES,
		.RecordAlignmentInBytes = D3D12_RAYTRACING_SHADER_RECORD_BYTE_ALIGNMENT,
		.TableAlignmentInBytes = D3D12_RAYTRACING_SHADER_TABLE_BYTE_ALIGNMENT,
		.MaximumRecordStrideInBytes = D3D12_RAYTRACING_MAX_SHADER_RECORD_STRIDE
	};

	std::vector<std::byte> bytes;
	const auto appendRegion = [&](std::span<const RhiRayTracingShaderRecord> records)
	{
		const std::vector<std::byte> identifiers = CollectShaderIdentifiers(*pipeline, records);
		return RhiRayTracingShaderTablePacking::AppendRegion(records, identifiers, packingRules, bytes);
	};

	m_rayGeneration = appendRegion(desc.RayGenerationRecords);
	m_miss = appendRegion(desc.MissRecords);
	m_hitGroup = appendRegion(desc.HitGroupRecords);
	m_callable = appendRegion(desc.CallableRecords);
	HRESULT mapStatus = S_OK;
	m_allocation = rhi.GetMemoryAllocator().CreateInitializedUploadBuffer(bytes, RhiMemoryCategory::Upload, L"RHI_UploadBuffer", D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT, &mapStatus);
	CHECK_D3D12(mapStatus);
	if (!m_allocation)
	{
		Diagnostics::Fatal(g_d3d12ShaderTableLogger, __FILE__, __LINE__, "Failed to allocate the D3D12 shader-table upload buffer.");
	}
	if (desc.DebugName != nullptr)
	{
		m_allocation->Resource->SetName(desc.DebugName);
	}
}

D3D12RayTracingShaderTable::~D3D12RayTracingShaderTable() noexcept
{
	if (m_allocation != nullptr)
	{
		m_resourceService->ReleaseOwnedResource(MakeD3D12OwnedResourceHandle(std::move(m_allocation)));
	}
}

D3D12_GPU_VIRTUAL_ADDRESS D3D12RayTracingShaderTable::GetGpuAddress() const noexcept
{
	return m_allocation != nullptr && m_allocation->Resource != nullptr ? m_allocation->Resource->GetGPUVirtualAddress() : 0;
}
