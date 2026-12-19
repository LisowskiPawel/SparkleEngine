#pragma once

#include "RHI/Public/Shaders/ShaderReflection.h"

#include <cstdint>
#include <string>
#include <vector>

// In-memory ShaderReflection used by the cook pipeline.
// Strings stay inline here and are interned during serialization.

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
