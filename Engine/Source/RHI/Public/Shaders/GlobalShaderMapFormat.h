// The binary layout that the shader cooker writes and the runtime reads.

#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Shaders/ShaderReflection.h"
#include "RHI/Public/Shaders/ShaderStage.h"
#include "RHI/Public/Shaders/ShaderTarget.h"

#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>

using ShaderTypeId = std::uint64_t;
using ShaderCodeHash = std::uint64_t;
using ShaderParameterSignature = std::uint64_t;

struct ShaderParameterDesc;

SPARKLE_RHI_API ShaderTypeId BuildShaderTypeId(std::string_view shaderName) noexcept;
SPARKLE_RHI_API ShaderParameterSignature BuildShaderParameterSignature(std::span<const ShaderParameterDesc> parameters) noexcept;

inline constexpr std::uint32_t kGlobalShaderMapMagic = 0x34414D53u; // SMA4 requires the packed ray hit and mesh instance layouts.
inline constexpr std::uint32_t kCookedShaderLibraryMagic = 0x32494C53u;

// The two files of a cooked shader set, inside the cooked shader folder.
inline constexpr std::string_view kGlobalShaderMapFileName = "GlobalShaderMap.smap";
inline constexpr std::string_view kCookedShaderLibraryFileName = "CookedShaderLibrary.slib";

enum class ShaderFeatureFlags : std::uint32_t
{
	None = 0,
	UsesInlineRayQuery = 1u << 0u,
	UsesAccelerationStructure = 1u << 1u,
	UsesDescriptorIndexing = 1u << 2u,
	UsesFloat64 = 1u << 3u,
};

struct RayTracingShaderMetadata final
{
	std::uint32_t PayloadSizeInBytes = 0;
	std::uint32_t AttributeSizeInBytes = 0;
	std::uint32_t MinimumRecursionDepth = 0;

	constexpr bool operator==(const RayTracingShaderMetadata&) const noexcept = default;
	SPARKLE_RHI_API const char* FindContractError(ShaderStage stage) const noexcept;
};

struct RayTracingTriangleAttributeLayout final
{
	float Barycentrics[2] = {};
};

template <typename TPayload, typename TAttributes> consteval RayTracingShaderMetadata BuildRayTracingShaderMetadata(std::uint32_t minimumRecursionDepth) noexcept
{
	static_assert(std::is_standard_layout_v<TPayload> && std::is_trivially_copyable_v<TPayload>);
	static_assert(std::is_standard_layout_v<TAttributes> && std::is_trivially_copyable_v<TAttributes>);

	auto rayTracingShaderMetadata = RayTracingShaderMetadata{
		.PayloadSizeInBytes = static_cast<std::uint32_t>(sizeof(TPayload)),
		.AttributeSizeInBytes = static_cast<std::uint32_t>(sizeof(TAttributes)),
		.MinimumRecursionDepth = minimumRecursionDepth};
	return rayTracingShaderMetadata;
}

SPARKLE_RHI_API ShaderFeatureFlags operator|(ShaderFeatureFlags lhs, ShaderFeatureFlags rhs) noexcept;
SPARKLE_RHI_API ShaderFeatureFlags& operator|=(ShaderFeatureFlags& lhs, ShaderFeatureFlags rhs) noexcept;
SPARKLE_RHI_API bool HasShaderFeature(ShaderFeatureFlags value, ShaderFeatureFlags flag) noexcept;

struct ShaderMapStringRef
{
	std::uint32_t OffsetInBytes = 0;
	std::uint32_t SizeInBytes = 0;

	constexpr bool IsValid() const noexcept
	{
		const bool bValid = SizeInBytes > 0;
		return bValid;
	}
};

struct ShaderCodeBlobRef
{
	std::uint32_t OffsetInBytes = 0;
	std::uint32_t SizeInBytes = 0;

	constexpr bool IsValid() const noexcept
	{
		const bool bValid = SizeInBytes > 0;
		return bValid;
	}
};

struct GlobalShaderMapHeader
{
	std::uint32_t Magic = kGlobalShaderMapMagic;
	std::uint32_t EntryCount = 0;

	// The same in the shader map and the code library of one cook.
	std::uint64_t CookHash = 0;
	std::uint32_t ReservedBindingCount = 0;
	std::uint32_t ReflectionRecordCount = 0;
	std::uint32_t ResourceBindingRecordCount = 0;
	std::uint32_t ReservedReflectionCounts[5] = {};
	std::uint32_t StringTableSizeInBytes = 0;
	std::uint32_t Reserved = 0;

	constexpr bool HasExpectedLayout() const noexcept
	{
		for (const std::uint32_t count : ReservedReflectionCounts)
		{
			const bool bHasCount = count != 0;
			if (bHasCount)
			{
				return false;
			}
		}

		const bool bExpectedLayout = Magic == kGlobalShaderMapMagic && ReservedBindingCount == 0;
		return bExpectedLayout;
	}
};

struct GlobalShaderMapEntry
{
	ShaderTypeId ShaderType = 0;
	ShaderTarget Target = kDefaultShaderTarget;
	ShaderStage Stage = ShaderStage::Count;
	ShaderBinaryFormat BinaryFormat = ShaderBinaryFormat::Dxil;
	ShaderFeatureFlags Features = ShaderFeatureFlags::None;
	ShaderCodeHash CodeHash = 0;
	ShaderParameterSignature ParameterSignature = 0;
	std::uint64_t CompileInputHash = 0;
	std::uint64_t BackendVersion = 0;
	ShaderMapStringRef ShaderName = {};
	ShaderMapStringRef EntryPoint = {};
	ShaderMapStringRef BackendName = {};
	ShaderMapStringRef CodegenTarget = {};
	std::uint32_t ReservedBindings[2] = {};
	std::uint32_t ReflectionRecordIndex = 0;
	std::uint32_t RayPayloadSizeInBytes = 0;
	std::uint32_t RayAttributeSizeInBytes = 0;
	std::uint32_t MinimumRayRecursionDepth = 0;
	// Keep the binary layout of existing shader maps.
	std::uint32_t ReservedRayTracingFields[2] = {};
	std::uint64_t ReservedRayTracingSignature = 0;

	constexpr RayTracingShaderMetadata GetRayTracingMetadata() const noexcept
	{
		RayTracingShaderMetadata rayTracingMetadata = {RayPayloadSizeInBytes, RayAttributeSizeInBytes, MinimumRayRecursionDepth};
		return rayTracingMetadata;
	}
};

struct CookedShaderLibraryHeader
{
	std::uint32_t Magic = kCookedShaderLibraryMagic;
	std::uint32_t RecordCount = 0;
	std::uint64_t CookHash = 0;
	std::uint32_t CodeBlobSizeInBytes = 0;
	std::uint32_t Reserved = 0;
};

struct CookedShaderCodeRecord
{
	ShaderCodeHash CodeHash = 0;
	ShaderCodeBlobRef Code = {};
};

constexpr std::uint64_t MeasureGlobalShaderMap(const GlobalShaderMapHeader& header) noexcept
{
	const auto entryBytes = sizeof(GlobalShaderMapEntry) * static_cast<std::uint64_t>(header.EntryCount);
	const auto reflectionBytes = sizeof(CookedShaderReflectionRecord) * static_cast<std::uint64_t>(header.ReflectionRecordCount);
	const auto bindingBytes = sizeof(CookedShaderResourceBindingRecord) * static_cast<std::uint64_t>(header.ResourceBindingRecordCount);
	const auto measureGlobalShaderMap = sizeof(header) + entryBytes + reflectionBytes + bindingBytes + header.StringTableSizeInBytes;
	return measureGlobalShaderMap;
}

constexpr std::uint64_t MeasureCookedShaderLibrary(const CookedShaderLibraryHeader& header) noexcept
{
	const auto recordBytes = sizeof(CookedShaderCodeRecord) * static_cast<std::uint64_t>(header.RecordCount);
	const auto measureCookedShaderLibrary = sizeof(header) + recordBytes + header.CodeBlobSizeInBytes;
	return measureCookedShaderLibrary;
}

static_assert(std::is_trivially_copyable_v<GlobalShaderMapHeader>);
static_assert(sizeof(GlobalShaderMapHeader) == 56 && std::has_unique_object_representations_v<GlobalShaderMapHeader>, "serialized map headers must have no hidden padding.");
static_assert(std::is_trivially_copyable_v<GlobalShaderMapEntry>);
static_assert(sizeof(GlobalShaderMapEntry) == 120 && std::has_unique_object_representations_v<GlobalShaderMapEntry>, "serialized map entries must have no hidden padding.");
static_assert(std::is_trivially_copyable_v<CookedShaderLibraryHeader>);
static_assert(std::is_trivially_copyable_v<CookedShaderCodeRecord>);
