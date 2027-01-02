// What the selected device supports, in terms every backend can answer.

#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/Shaders/ShaderTarget.h"

#include <array>
#include <cstdint>
#include <string>

// Per-frame storage is sized for this many frames in flight.
inline constexpr std::uint32_t kRhiMaxFrameSlotCount = 3u;

struct RhiDescriptorIndexingCapabilities
{
	bool bNonUniformSampledImages = false;
	bool bSupportsPartiallyBoundDescriptorArrays = false;
};

struct RhiAdapterIdentity
{
	std::string Name;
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
	PixelFormat::R8_UNorm,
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
	RhiBackendApi BackendApi = RhiBackendApi::Unknown;
	ShaderBinaryFormat RuntimeShaderBinaryFormat = ShaderBinaryFormat::Dxil;
	std::uint32_t MaxDescriptorTableEntries = 0;
	RhiDescriptorIndexingCapabilities DescriptorIndexing;
	std::uint32_t MaximumFramesInFlight = 0;

	// The rows of a texture copied to or from a buffer start at multiples of this many bytes.
	std::uint32_t TextureRowPitchAlignment = 1;
	std::array<RhiFormatSupport, kRhiCapabilityPixelFormats.size()> FormatSupport = {};
	RhiRayTracingCapabilities RayTracing;
	bool bSupportsShaderFloat64 = false;
	RhiQueueCapabilities Queues;
	RhiAdapterIdentity Adapter;

	SPARKLE_RHI_API const RhiFormatSupport* FindFormatSupport(PixelFormat format) const noexcept;
};
