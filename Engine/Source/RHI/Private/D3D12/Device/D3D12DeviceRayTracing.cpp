#include "PCH.h"

#include "D3D12/Device/D3D12Device.h"

static constexpr std::uint32_t kD3D12RayTracingMaxDeclarableShaderPayloadSizeInBytes = 4096;

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12RhiLogger, "RHI.D3D12");

void D3D12Device::BuildRayTracingCapabilities() noexcept
{
	m_rayTracingCapabilities = {};

	if (!m_device)
	{
		Diagnostics::Fatal(g_d3d12RhiLogger, __FILE__, __LINE__, "BuildRayTracingCapabilities called before device creation");
		return;
	}

	D3D12_FEATURE_DATA_D3D12_OPTIONS5 options5{};
	const HRESULT hr = m_device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options5, sizeof(options5));
	if (SUCCEEDED(hr))
	{
		m_rayTracingCapabilities.bSupportsAccelerationStructure = options5.RaytracingTier >= D3D12_RAYTRACING_TIER_1_0;
		m_rayTracingCapabilities.bSupportsInlineRayQuery = options5.RaytracingTier >= D3D12_RAYTRACING_TIER_1_1;
		m_rayTracingCapabilities.bSupportsRayTracingPipeline = options5.RaytracingTier >= D3D12_RAYTRACING_TIER_1_0;
		if (m_rayTracingCapabilities.bSupportsAccelerationStructure)
		{
			m_rayTracingCapabilities.MaxTraceRecursionDepth = D3D12_RAYTRACING_MAX_DECLARABLE_TRACE_RECURSION_DEPTH;
			m_rayTracingCapabilities.MaxRayPayloadSizeInBytes = std::min(kD3D12RayTracingMaxDeclarableShaderPayloadSizeInBytes, kRhiRayTracingMaxPayloadSizeInBytes);
			m_rayTracingCapabilities.MaxRayAttributeSizeInBytes = D3D12_RAYTRACING_MAX_ATTRIBUTE_SIZE_IN_BYTES;
			m_rayTracingCapabilities.ShaderGroupHandleSizeInBytes = D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES;
			m_rayTracingCapabilities.ShaderTableAlignmentInBytes = D3D12_RAYTRACING_SHADER_TABLE_BYTE_ALIGNMENT;
			m_rayTracingCapabilities.ShaderTableRecordAlignmentInBytes = D3D12_RAYTRACING_SHADER_RECORD_BYTE_ALIGNMENT;
			m_rayTracingCapabilities.MaxShaderTableRecordStrideInBytes = D3D12_RAYTRACING_MAX_SHADER_RECORD_STRIDE;
			m_rayTracingCapabilities.AccelerationStructureByteAlignment = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BYTE_ALIGNMENT;
			m_rayTracingCapabilities.ScratchBufferByteAlignment = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BYTE_ALIGNMENT;
		}
	}
	else
	{
		SPDLOG_LOGGER_WARN(g_d3d12RhiLogger, "CheckFeatureSupport(OPTIONS5) failed hr={:#010x}; ray tracing assumed unsupported.", static_cast<uint32_t>(hr));
	}
}

RhiRayTracingCapabilities D3D12Device::GetRayTracingCapabilities() const noexcept
{
	return m_rayTracingCapabilities;
}
