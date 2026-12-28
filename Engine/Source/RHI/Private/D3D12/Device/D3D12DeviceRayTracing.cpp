// Reads the ray-tracing limits of the D3D12 device.

#include "D3D12/Device/D3D12Device.h"

void D3D12Device::BuildRayTracingCapabilities() noexcept
{
	D3D12_FEATURE_DATA_D3D12_OPTIONS5 options{};
	const HRESULT result = m_device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options, sizeof(options));
	const bool bUnsupportedRayTracing = FAILED(result) || options.RaytracingTier < D3D12_RAYTRACING_TIER_1_0;
	if (bUnsupportedRayTracing)
	{
		return;
	}

	m_rayTracingCapabilities = {
		.bSupportsAccelerationStructure = true,
		.bSupportsInlineRayQuery = options.RaytracingTier >= D3D12_RAYTRACING_TIER_1_1,
		.bSupportsRayTracingPipeline = true,
		.MaxTraceRecursionDepth = D3D12_RAYTRACING_MAX_DECLARABLE_TRACE_RECURSION_DEPTH,
		.MaxRayPayloadSizeInBytes = kRhiRayTracingMaxPayloadSizeInBytes,
		.MaxRayAttributeSizeInBytes = D3D12_RAYTRACING_MAX_ATTRIBUTE_SIZE_IN_BYTES,
		.ShaderGroupHandleSizeInBytes = D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES,
		.ShaderTableAlignmentInBytes = D3D12_RAYTRACING_SHADER_TABLE_BYTE_ALIGNMENT,
		.ShaderTableRecordAlignmentInBytes = D3D12_RAYTRACING_SHADER_RECORD_BYTE_ALIGNMENT,
		.MaxShaderTableRecordStrideInBytes = D3D12_RAYTRACING_MAX_SHADER_RECORD_STRIDE,
		.AccelerationStructureByteAlignment = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BYTE_ALIGNMENT,
		.ScratchBufferByteAlignment = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BYTE_ALIGNMENT};
}
