// What the cook learns about a compiled shader's resources and constants, independent of the backend that reported it.

#pragma once

#include "RHI/Public/Shaders/ShaderReflection.h"

#include <cstdint>
#include <span>
#include <string>
#include <vector>

struct ShaderCompileJob;
struct ShaderDescriptorBinding;
struct ShaderRegistrationDesc;

struct ShaderReflectionConstantBufferMember final
{
	std::string Name;
	std::uint32_t OffsetInBytes = 0;
	std::uint32_t SizeInBytes = 0;
};

struct ShaderReflectionConstantBuffer final
{
	std::string Name;
	std::vector<ShaderReflectionConstantBufferMember> Members;
};

struct ShaderReflectionResourceBinding final
{
	std::string Name;
	CookedShaderResourceKind Kind = CookedShaderResourceKind::Unknown;
	CookedShaderResourceDimension Dimension = CookedShaderResourceDimension::Unknown;
	std::uint32_t Set = 0;
	std::uint32_t Slot = 0;
	std::uint32_t ArrayCount = 1;
};

struct ShaderReflection final
{
	std::vector<ShaderReflectionResourceBinding> Bindings;
	std::vector<ShaderReflectionConstantBuffer> ConstantBuffers;
};

// Reads the reflection payload of a stage shader, or of the registered export in a ray-tracing library.
ShaderReflection ExtractDxilReflection(std::span<const std::uint8_t> payload, const ShaderRegistrationDesc& shader);

// Moves descriptors to their canonical bindings in place, then reflects the final code.
ShaderReflection NormalizeAndReflectSpirV(std::vector<std::uint8_t>& bytecode, std::span<const ShaderDescriptorBinding> remaps);

// Guards the C++/shader binding contract: a compiled shader must expose exactly what its C++ parameters declare.
void VerifyCookedShaderParameters(const ShaderCompileJob& job, const ShaderReflection& reflection);
