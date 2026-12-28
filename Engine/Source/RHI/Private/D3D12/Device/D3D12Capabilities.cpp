// Reports what the D3D12 device supports in neutral terms.

#include "D3D12/Device/D3D12Capabilities.h"

#include "D3D12/Device/D3D12Device.h"
#include "D3D12/D3D12TypeConversions.h"
#include "RHI/Public/Shaders/ShaderTarget.h"
#include "Core/Public/Strings/StringUtils.h"

#include <cstring>

RhiAdapterIdentity BuildD3D12AdapterIdentity(const D3D12Device& device) noexcept
{
	DXGI_ADAPTER_DESC1 desc{};
	const auto result = device.GetAdapter()->GetDesc1(&desc);
	const bool bResultFailed = FAILED(result);
	if (bResultFailed)
	{
		return {};
	}

	RhiAdapterIdentity identity{.Name = Strings::ToNarrow(desc.Description), .VendorId = desc.VendorId, .DeviceId = desc.DeviceId};
	static_assert(sizeof(desc.AdapterLuid) <= identity.NativeLuid.size());
	auto* const nativeLuidData = identity.NativeLuid.data();
	std::memcpy(nativeLuidData, &desc.AdapterLuid, sizeof(desc.AdapterLuid));
	identity.NativeLuidSizeInBytes = sizeof(desc.AdapterLuid);
	return identity;
}

static RhiFormatSupport QueryFormatSupport(D3D12Device& device, PixelFormat format) noexcept
{
	RhiFormatSupport support{.Format = format};
	const bool bIsUnknown = format == PixelFormat::Unknown;
	if (bIsUnknown)
	{
		return support;
	}

	D3D12_FEATURE_DATA_FORMAT_SUPPORT data{};
	data.Format = D3D12TypeConversions::ToDxgiFormat(format);
	const HRESULT supportResult = device.GetNativeDevice()->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &data, sizeof(data));
	const bool bUnsupportedFormat = data.Format == DXGI_FORMAT_UNKNOWN || FAILED(supportResult);
	if (bUnsupportedFormat)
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

RhiCapabilities BuildD3D12Capabilities(D3D12Device& device, std::uint32_t maximumFramesInFlight) noexcept
{
	RhiCapabilities capabilities{};
	capabilities.BackendApi = RhiBackendApi::D3D12;
	capabilities.RuntimeShaderBinaryFormat = ShaderBinaryFormat::Dxil;

	capabilities.MaxDescriptorTableEntries = D3D12_MAX_SHADER_VISIBLE_DESCRIPTOR_HEAP_SIZE_TIER_2;

	capabilities.DescriptorIndexing = RhiDescriptorIndexingCapabilities{.bNonUniformSampledImages = true, .bSupportsPartiallyBoundDescriptorArrays = true};

	capabilities.MaximumFramesInFlight = maximumFramesInFlight;
	capabilities.TextureRowPitchAlignment = D3D12_TEXTURE_DATA_PITCH_ALIGNMENT;

	for (std::size_t index = 0; index < capabilities.FormatSupport.size(); ++index)
	{
		capabilities.FormatSupport[index] = QueryFormatSupport(device, kRhiCapabilityPixelFormats[index]);
	}

	capabilities.RayTracing = device.GetRayTracingCapabilities();

	D3D12_FEATURE_DATA_D3D12_OPTIONS options{};
	const auto result = device.GetNativeDevice()->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &options, sizeof(options));
	capabilities.bSupportsShaderFloat64 = SUCCEEDED(result) && options.DoublePrecisionFloatShaderOps != FALSE;
	capabilities.Queues.Set(RhiQueueType::Graphics, true, true);
	capabilities.Queues.Set(RhiQueueType::Compute, true, true);
	capabilities.Queues.Set(RhiQueueType::Copy, true, true);
	capabilities.Adapter = BuildD3D12AdapterIdentity(device);
	return capabilities;
}
