#include "PCH.h"

#include "D3D12/Commands/D3D12RenderCommandList.h"
#include "D3D12/Pipeline/D3D12RayTracingPipeline.h"
#include "D3D12/RayTracing/D3D12RayTracingShaderTable.h"

#include "D3D12/D3D12RenderHardwareInterface.h"
#include "D3D12/D3D12TypeConversions.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Validation/RhiContract.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12RenderCommandListLogger, "RHI.D3D12.CommandList");

void D3D12RenderCommandList::SetRayTracingPipeline(const RayTracingPipeline& pipeline) noexcept
{
	const auto* nativePipeline = dynamic_cast<const D3D12RayTracingPipeline*>(&pipeline);
	if (nativePipeline == nullptr)
	{
		Diagnostics::Fatal(g_d3d12RenderCommandListLogger, __FILE__, __LINE__, "D3D12 ray-tracing pipeline binding received a foreign pipeline.");
	}
	m_commandList->SetPipelineState1(nativePipeline->GetStateObject());
	m_boundRayTracingPipeline = &pipeline;
}

void D3D12RenderCommandList::BuildBottomLevelAccelerationStructure(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept
{
	const auto scratchGpuAddress = ResolveBufferAddress(scratch);
	const auto resultGpuAddress = ResolveBufferAddress(destination);
	const D3D12_GPU_VIRTUAL_ADDRESS vertexBufferAddress = ResolveBufferAddress(geometry.VertexBuffer.Resource, geometry.VertexBuffer.OffsetInBytes);

	const D3D12_GPU_VIRTUAL_ADDRESS indexBufferAddress = ResolveBufferAddress(geometry.IndexBuffer.Resource, geometry.IndexBuffer.OffsetInBytes);
	const bool bGeometryValid = RhiContract::IsRayTracingGeometryDescUsable(geometry);
	const bool bBuffersValid = vertexBufferAddress != 0 && indexBufferAddress != 0;
	const bool bOutputValid = scratchGpuAddress != 0 && resultGpuAddress != 0;

	const bool bInputsValid = bGeometryValid && bBuffersValid;
	if (!bInputsValid || !bOutputValid)
	{
		Diagnostics::Fatal(g_d3d12RenderCommandListLogger, __FILE__, __LINE__, "D3D12 BLAS build received incomplete geometry or GPU addresses.");
	}

	TrackResource(geometry.VertexBuffer.Resource);
	TrackResource(geometry.IndexBuffer.Resource);
	TrackResource(scratch);
	TrackResource(destination);

	const auto nativeGeometry = D3D12TypeConversions::BuildTriangleGeometry(geometry, vertexBufferAddress, indexBufferAddress);
	D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC buildDesc{};
	buildDesc.Inputs = D3D12TypeConversions::BuildBlasInputs(nativeGeometry);
	buildDesc.ScratchAccelerationStructureData = scratchGpuAddress;
	buildDesc.DestAccelerationStructureData = resultGpuAddress;
	m_commandList->BuildRaytracingAccelerationStructure(&buildDesc, 0, nullptr);
}

D3D12_GPU_VIRTUAL_ADDRESS D3D12RenderCommandList::ResolveBufferAddress(RhiResourceHandle handle, std::uint64_t offsetInBytes) noexcept
{
	ID3D12Resource* const resource = static_cast<ID3D12Resource*>(handle.Value);
	const auto baseAddress = resource != nullptr ? resource->GetGPUVirtualAddress() : 0;
	return baseAddress != 0 ? baseAddress + offsetInBytes : 0;
}

void D3D12RenderCommandList::BuildTlas(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, ERhiTlasBuildMode buildMode) noexcept
{
	const auto instanceDescsGpuAddress = ResolveBufferAddress(instances);
	const auto scratchGpuAddress = ResolveBufferAddress(scratch);
	const auto resultGpuAddress = ResolveBufferAddress(destination);
	const bool bOutputValid = scratchGpuAddress != 0 && resultGpuAddress != 0;
	if (instanceDescsGpuAddress == 0 || !bOutputValid)
	{
		Diagnostics::Fatal(g_d3d12RenderCommandListLogger, __FILE__, __LINE__, "D3D12 TLAS build received an empty GPU address.");
	}

	TrackResource(instances);
	TrackResource(scratch);
	TrackResource(destination);

	D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC buildDesc{};
	buildDesc.Inputs = D3D12TypeConversions::BuildTlasInputs(instanceCount, buildMode, instanceDescsGpuAddress);
	buildDesc.ScratchAccelerationStructureData = scratchGpuAddress;
	buildDesc.DestAccelerationStructureData = resultGpuAddress;
	buildDesc.SourceAccelerationStructureData = buildMode == ERhiTlasBuildMode::Update ? resultGpuAddress : 0;
	m_commandList->BuildRaytracingAccelerationStructure(&buildDesc, 0, nullptr);
}

void D3D12RenderCommandList::TraceRays(const TraceRaysDesc& desc) noexcept
{
	RhiContract::ValidateTraceRaysDesc(desc, m_queueType, m_boundRayTracingPipeline);
	const auto* table = dynamic_cast<const D3D12RayTracingShaderTable*>(desc.ShaderTable);
	if (table == nullptr)
	{
		Diagnostics::Fatal(g_d3d12RenderCommandListLogger, __FILE__, __LINE__, "D3D12 TraceRays received a foreign shader table.");
	}
	TrackResource(table->GetResource());
	const D3D12_GPU_VIRTUAL_ADDRESS baseAddress = table->GetGpuAddress();
	const RhiRayTracingShaderTableRegions& regions = table->GetRegions();
	const auto nativeRegion = [baseAddress](const RhiRayTracingShaderTableRegion& region)
	{
		return D3D12_GPU_VIRTUAL_ADDRESS_RANGE_AND_STRIDE{
		    .StartAddress = region.SizeInBytes != 0 ? baseAddress + region.OffsetInBytes : 0,
		    .SizeInBytes = region.SizeInBytes,
		    .StrideInBytes = region.StrideInBytes};
	};

	const D3D12_DISPATCH_RAYS_DESC nativeDesc{
	    .RayGenerationShaderRecord = {baseAddress + regions.RayGeneration.OffsetInBytes, regions.RayGeneration.SizeInBytes},
	    .MissShaderTable = nativeRegion(regions.Miss),
	    .HitGroupTable = nativeRegion(regions.HitGroup),
	    .Width = desc.Width,
	    .Height = desc.Height,
	    .Depth = desc.Depth};
	m_commandList->DispatchRays(&nativeDesc);
}
