#include "D3D12/D3D12PCH.h"
#include "D3D12/Device/D3D12Capabilities.h"

#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Device/D3D12ExternalFeatureInteropCapabilities.h"
#include "D3D12/SwapChain/D3D12SwapChain.h"
#include "D3D12/D3D12TypeConversions.h"
#include "Diagnostics/RhiDiagnostics.h"
#include "Shaders/ShaderTarget.h"

static RhiFormatSupport QueryFormatSupport(D3D12Rhi& rhi, PixelFormat format) noexcept
{
	RhiFormatSupport support{.Format = format};
	if (format == PixelFormat::Unknown)
	{
		return support;
	}

	D3D12_FEATURE_DATA_FORMAT_SUPPORT data{};
	data.Format = D3D12TypeConversions::ToDxgiFormat(format);
	const HRESULT supportResult = rhi.GetDevice()->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &data, sizeof(data));
	if (data.Format == DXGI_FORMAT_UNKNOWN || FAILED(supportResult))
	{
		return support;
	}

	support.bSupportsTexture = (data.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURE2D) != 0;
	support.bSupportsShaderResource = (data.Support1 & (D3D12_FORMAT_SUPPORT1_SHADER_LOAD | D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE)) != 0;
	support.bSupportsUnorderedAccess = (data.Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_STORE) != 0;
	support.bSupportsRenderTarget = (data.Support1 & D3D12_FORMAT_SUPPORT1_RENDER_TARGET) != 0;
	support.bSupportsDepthStencil = (data.Support1 & D3D12_FORMAT_SUPPORT1_DEPTH_STENCIL) != 0;
	return support;
}

static RhiDiagnosticsCapabilities DescribeDiagnostics(const D3D12Rhi& rhi, const RenderDiagnostics& diagnostics) noexcept
{
	const RenderMemoryDiagnostics* const memory = diagnostics.GetMemoryDiagnostics();
	return RhiDiagnosticsCapabilities{
	    .bValidationEnabled = rhi.IsValidationEnabled(),
	    .bSupportsObjectNames = true,
	    .bSupportsGpuEvents = SPARKLE_RHI_WITH_D3D12_PIX_EVENTS != 0,
	    .bSupportsTimestampQueries = diagnostics.GetTimingDiagnostics() != nullptr,
	    .bSupportsDebugMessages = diagnostics.GetMessageDiagnostics() != nullptr,
	    .bSupportsLiveObjectReports = rhi.IsValidationEnabled(),
	    .bSupportsCrashDiagnostics = rhi.SupportsCrashDiagnostics(),
	    .bSupportsMemoryDiagnostics = memory != nullptr,
	    .bSupportsMemoryBudgetQueries = memory != nullptr && memory->SupportsBudgetQueries()};
}

RhiCapabilities BuildD3D12Capabilities(D3D12Rhi& rhi, D3D12SwapChain& swapChain, const RenderDiagnostics& diagnostics) noexcept
{
	RhiCapabilities capabilities{};
	capabilities.BackendApi = ERhiBackendApi::D3D12;
	capabilities.RuntimeShaderBinaryFormat = ShaderBinaryFormat::Dxil;

	capabilities.BindingLimits = RhiBindingLimits{
	    .MaxDescriptorSets = 1,
	    .MaxShaderResourceDescriptors = D3D12_MAX_SHADER_VISIBLE_DESCRIPTOR_HEAP_SIZE_TIER_2,
	    .MaxSamplerDescriptors = D3D12_MAX_SHADER_VISIBLE_SAMPLER_HEAP_SIZE,
	    .MaxDescriptorTableEntries = D3D12_MAX_SHADER_VISIBLE_DESCRIPTOR_HEAP_SIZE_TIER_2,
	    .MaxPushConstantBytes = 256};

	capabilities.DescriptorIndexing = RhiDescriptorIndexingCapabilities{.bNonUniformSampledImages = true, .bSupportsPartiallyBoundDescriptorArrays = true};
	capabilities.UploadReadback = RhiUploadReadbackCapabilities{.bSupportsBufferUpload = true, .bSupportsTextureUpload = true, .bSupportsReadback = true};

	capabilities.Presentation = RhiPresentationCapabilities{
	    .BackBufferCount = swapChain.GetBackBufferCount(),
	    .MaximumFramesInFlight = swapChain.GetMaximumFramesInFlight(),
	    .Throttle = ERhiPresentationThrottle::FrameLatencyWaitableObject};

	for (std::size_t index = 0; index < capabilities.FormatSupport.size(); ++index)
	{
		capabilities.FormatSupport[index] = QueryFormatSupport(rhi, kRhiCapabilityPixelFormats[index]);
	}
	capabilities.Diagnostics = DescribeDiagnostics(rhi, diagnostics);
	capabilities.RayTracing = rhi.GetRayTracingCapabilities();
	D3D12_FEATURE_DATA_D3D12_OPTIONS options{};
	capabilities.bSupportsShaderFloat64 = SUCCEEDED(rhi.GetDevice()->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &options, sizeof(options))) && options.DoublePrecisionFloatShaderOps != FALSE;
	capabilities.bSupportsMeshShaders = false;
	capabilities.bSupportsTaskShaders = false;
	capabilities.Queues.Set(ERhiQueueType::Graphics, true, true);
	capabilities.Queues.Set(ERhiQueueType::Compute, true, true);
	capabilities.Queues.Set(ERhiQueueType::Copy, true, true);
	capabilities.ExternalFeatureInterop = BuildD3D12ExternalFeatureInteropCapabilities(&rhi, rhi.GetDevice() != nullptr);
	return capabilities;
}
