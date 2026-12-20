#pragma once

#include <cstdint>
#include <type_traits>

// ShaderReflection — backend-neutral reflection metadata extracted from a
// compiled shader binary by the offline cooker and serialized into the shader
// map. Runtime modules consume it to build binding layouts and verify C++
// parameter declarations against the compiled shader ABI.
//
// The POD records are serialized directly. String references point into the
// map string table.

constexpr std::uint32_t kReservedReflectionBufferIndex = 0xFFFFFFFFu;

enum class CookedShaderResourceKind : std::uint8_t
{
	Unknown = 0,
	ConstantBuffer,
	Texture,
	StructuredBuffer,
	ByteAddressBuffer,
	TypedBuffer,
	RWTexture,
	RWStructuredBuffer,
	RWByteAddressBuffer,
	RWTypedBuffer,
	Sampler,
	AccelerationStructure,
	PushConstantBlock,
};

enum class CookedShaderResourceDimension : std::uint8_t
{
	Unknown = 0,
	Buffer,
	Texture1D,
	Texture1DArray,
	Texture2D,
	Texture2DArray,
	Texture2DMS,
	Texture2DMSArray,
	Texture3D,
	TextureCube,
	TextureCubeArray,
};

// One resource binding declared by the shader. Slot/space follow the HLSL/
// SPIR-V binding model; both backends populate these in the same scheme:
// `Set` is `space` for HLSL register notation and `set` for SPIR-V; `Slot`
// is the register number / SPIR-V binding number.
struct CookedShaderResourceBindingRecord
{
	std::uint32_t NameOffsetInBytes = 0;
	std::uint32_t NameSizeInBytes = 0;
	CookedShaderResourceKind Kind = CookedShaderResourceKind::Unknown;
	CookedShaderResourceDimension Dimension = CookedShaderResourceDimension::Unknown;
	std::uint16_t Reserved0 = 0;
	std::uint32_t Set = 0;
	std::uint32_t Slot = 0;
	std::uint32_t ArrayCount = 1;
	std::uint32_t Reserved1 = 0;
	std::uint32_t ReservedBufferIndex = kReservedReflectionBufferIndex;
};

// Each map entry references one contiguous range of reflected resources.
struct CookedShaderReflectionRecord
{
	std::uint32_t ResourceBindingOffset = 0;
	std::uint32_t ResourceBindingCount = 0;
	std::uint32_t Reserved[13] = {};
};

static_assert(sizeof(CookedShaderResourceBindingRecord) == 32 && std::has_unique_object_representations_v<CookedShaderResourceBindingRecord>);
static_assert(sizeof(CookedShaderReflectionRecord) == 60 && std::has_unique_object_representations_v<CookedShaderReflectionRecord>);
