// Records D3D12 acceleration-structure builds and ray dispatches.

#include "D3D12/Commands/D3D12CommandList.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Pipeline/D3D12RayTracingPipeline.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12CommandListLogger, "RHI.D3D12.CommandList");

void D3D12CommandList::RecordRayTracingPipeline(const RhiRayTracingPipeline& pipeline) noexcept
{
	ID3D12StateObject* const stateObject = static_cast<const D3D12RayTracingPipeline&>(pipeline).GetStateObject();
	m_commandList->SetPipelineState1(stateObject);
}

void D3D12CommandList::RecordBlasBuild(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept
{
	const D3D12_GPU_VIRTUAL_ADDRESS vertices = ResolveBufferAddress(geometry.VertexBuffer.Resource, geometry.VertexBuffer.OffsetInBytes);
	const D3D12_GPU_VIRTUAL_ADDRESS indices = ResolveBufferAddress(geometry.IndexBuffer.Resource, geometry.IndexBuffer.OffsetInBytes);
	const D3D12_RAYTRACING_GEOMETRY_DESC nativeGeometry = D3D12TypeConversions::BuildTriangleGeometry(geometry, vertices, indices);

	const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC buildDesc{
		.DestAccelerationStructureData = ResolveBufferAddress(destination),
		.Inputs = D3D12TypeConversions::BuildBlasInputs(nativeGeometry),
		.ScratchAccelerationStructureData = ResolveBufferAddress(scratch)};
	m_commandList->BuildRaytracingAccelerationStructure(&buildDesc, 0, nullptr);
}

void D3D12CommandList::RecordTlasBuild(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, RhiTlasBuildMode buildMode) noexcept
{
	const D3D12_GPU_VIRTUAL_ADDRESS instanceDescs = ResolveBufferAddress(instances);
	const D3D12_GPU_VIRTUAL_ADDRESS result = ResolveBufferAddress(destination);

	const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC buildDesc{
		.DestAccelerationStructureData = result,
		.Inputs = D3D12TypeConversions::BuildTlasInputs(instanceCount, buildMode, instanceDescs),
		.SourceAccelerationStructureData = buildMode == RhiTlasBuildMode::Update ? result : 0,
		.ScratchAccelerationStructureData = ResolveBufferAddress(scratch)};
	m_commandList->BuildRaytracingAccelerationStructure(&buildDesc, 0, nullptr);
}

D3D12_GPU_VIRTUAL_ADDRESS D3D12CommandList::ResolveBufferAddress(RhiResourceHandle handle, std::uint64_t offsetInBytes) noexcept
{
	ID3D12Resource* const resource = D3D12TypeConversions::ToResource(handle);
	const D3D12_GPU_VIRTUAL_ADDRESS baseAddress = resource != nullptr ? resource->GetGPUVirtualAddress() : 0;
	const bool bMissingBaseAddress = baseAddress == 0;
	if (bMissingBaseAddress)
	{
		Diagnostics::Fatal(g_d3d12CommandListLogger, __FILE__, __LINE__, "A D3D12 command references a buffer that has no GPU address.");
	}

	const auto bufferAddress = baseAddress + offsetInBytes;
	return bufferAddress;
}

static D3D12_GPU_VIRTUAL_ADDRESS_RANGE_AND_STRIDE ToNativeRegion(D3D12_GPU_VIRTUAL_ADDRESS table, const RhiRayTracingShaderTableRegion& region) noexcept
{
	D3D12_GPU_VIRTUAL_ADDRESS_RANGE_AND_STRIDE nativeRegion = {
		.StartAddress = region.SizeInBytes != 0 ? table + region.OffsetInBytes : 0,
		.SizeInBytes = region.SizeInBytes,
		.StrideInBytes = region.StrideInBytes};
	return nativeRegion;
}

void D3D12CommandList::RecordTraceRays(const RhiTraceRaysDesc& desc) noexcept
{
	const D3D12_GPU_VIRTUAL_ADDRESS table = desc.ShaderTable->GetGpuAddress();
	const RhiRayTracingShaderTableRegions& regions = desc.ShaderTable->GetRegions();

	const D3D12_DISPATCH_RAYS_DESC nativeDesc{
		.RayGenerationShaderRecord = {table + regions.RayGeneration.OffsetInBytes, regions.RayGeneration.SizeInBytes},
		.MissShaderTable = ToNativeRegion(table, regions.Miss),
		.HitGroupTable = ToNativeRegion(table, regions.HitGroup),
		.Width = desc.Width,
		.Height = desc.Height,
		.Depth = desc.Depth};
	m_commandList->DispatchRays(&nativeDesc);
}
