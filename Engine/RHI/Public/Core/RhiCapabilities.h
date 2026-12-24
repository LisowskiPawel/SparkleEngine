#pragma once

#include "RhiBackendApi.h"
#include "../RHIAPI.h"
#include "../Commands/RhiQueueCapabilities.h"
#include "../Formats/PixelFormat.h"
#include "../RayTracing/RhiRayTracingDesc.h"
#include "../Shaders/ShaderTarget.h"

#include <array>
#include <cstdint>
#include <string>

enum class ERhiMemoryAllocatorBackend : std::uint8_t
{
	Unknown = 0,
	D3D12Managed,
	VulkanManaged,
};

struct RhiDescriptorIndexingCapabilities
{
	bool bNonUniformSampledImages = false;
	bool bSupportsPartiallyBoundDescriptorArrays = false;
};

struct RhiAdapterIdentity
{
	std::string Name;
	std::string DriverDescription;
	std::uint32_t VendorId = 0;
	std::uint32_t DeviceId = 0;
	std::array<std::uint8_t, 8> NativeLuid = {};
	std::uint32_t NativeLuidSizeInBytes = 0;
};

struct RhiFormatSupport
{
	PixelFormat Format = PixelFormat::Unknown;
	bool bSupportsTexture = false;
	bool bSupportsShaderResource = false;
	bool bSupportsUnorderedAccess = false;
	bool bSupportsRenderTarget = false;
	bool bSupportsDepthStencil = false;
};

inline constexpr std::array<PixelFormat, 24> kRhiCapabilityPixelFormats = {
    PixelFormat::R32G32B32A32_Float,
    PixelFormat::R16G16B16A16_Float,
    PixelFormat::R8G8B8A8_UNorm,
    PixelFormat::R8G8B8A8_UNorm_Srgb,
    PixelFormat::R16G16_Float,
    PixelFormat::D32_Float,
    PixelFormat::R32_Float,
    PixelFormat::R32_UInt,
    PixelFormat::D24_UNorm_S8_UInt,
    PixelFormat::BC1_UNorm,
    PixelFormat::BC1_UNorm_Srgb,
    PixelFormat::BC2_UNorm,
    PixelFormat::BC2_UNorm_Srgb,
    PixelFormat::BC3_UNorm,
    PixelFormat::BC3_UNorm_Srgb,
    PixelFormat::BC4_UNorm,
    PixelFormat::BC4_SNorm,
    PixelFormat::BC5_UNorm,
    PixelFormat::BC5_SNorm,
    PixelFormat::B8G8R8A8_UNorm,
    PixelFormat::B8G8R8A8_UNorm_Srgb,
    PixelFormat::BC6H_UF16,
    PixelFormat::BC7_UNorm,
    PixelFormat::BC7_UNorm_Srgb,
};

struct RhiCapabilities
{
	ERhiBackendApi BackendApi = ERhiBackendApi::Unknown;
	ShaderBinaryFormat RuntimeShaderBinaryFormat = ShaderBinaryFormat::Dxil;
	std::uint32_t MaxDescriptorTableEntries = 0;
	RhiDescriptorIndexingCapabilities DescriptorIndexing;
	std::uint32_t MaximumFramesInFlight = 0;
	std::array<RhiFormatSupport, kRhiCapabilityPixelFormats.size()> FormatSupport = {};
	RhiRayTracingCapabilities RayTracing;
	bool bSupportsShaderFloat64 = false;
	RhiQueueCapabilities Queues;
	RhiAdapterIdentity Adapter;

	SPARKLE_RHI_API const RhiFormatSupport* FindFormatSupport(PixelFormat format) const noexcept;
};
