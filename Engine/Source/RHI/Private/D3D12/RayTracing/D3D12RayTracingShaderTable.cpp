#include "PCH.h"

#include "D3D12/RayTracing/D3D12RayTracingShaderTable.h"

#include "Core/Public/Diagnostics/Error.h"
#include "D3D12/Diagnostics/D3D12Verify.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Pipeline/D3D12RayTracingPipeline.h"
#include "D3D12/Resources/D3D12ResourceService.h"
#include "RayTracing/RhiRayTracingShaderTablePacking.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12ShaderTableLogger, "RHI.D3D12.UploadBuffer");

D3D12RayTracingShaderTable::D3D12RayTracingShaderTable(D3D12Device& device, D3D12ResourceService& resourceService, const RhiRayTracingShaderTableDesc& desc) :
	RhiRayTracingShaderTable(desc),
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

	const auto table = RhiRayTracingShaderTablePacking::Pack(desc,
	                                                         packingRules,
	                                                         [&](std::string_view exportName)
	                                                         {
		                                                         const auto* identifier = static_cast<const std::byte*>(pipeline->FindShaderIdentifier(exportName));
		                                                         return identifier ? std::span(identifier, D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES) : std::span<const std::byte>{};
	                                                         });
	SetLayout(table.Regions, table.Bytes.size());
	HRESULT mapStatus = S_OK;
	m_allocation = device.GetMemoryAllocator()
	                  .CreateInitializedUploadBuffer(table.Bytes, desc.DebugName != nullptr ? desc.DebugName : L"RHI_RayTracingShaderTable", D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT, &mapStatus);
	CHECK_D3D12(mapStatus);
	if (!m_allocation)
	{
		Diagnostics::Fatal(g_d3d12ShaderTableLogger, __FILE__, __LINE__, "Failed to allocate the D3D12 shader-table upload buffer.");
	}
}

D3D12RayTracingShaderTable::~D3D12RayTracingShaderTable() noexcept
{
	m_resourceService->ReleaseOwnedResource({m_allocation.release()});
}

D3D12_GPU_VIRTUAL_ADDRESS D3D12RayTracingShaderTable::GetGpuAddress() const noexcept
{
	return m_allocation->Resource->GetGPUVirtualAddress();
}
