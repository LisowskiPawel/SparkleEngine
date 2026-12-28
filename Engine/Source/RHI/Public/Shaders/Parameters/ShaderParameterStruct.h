// Describes the C++ parameter struct of a shader, so its members can be found by name.

#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterDesc.h"
#include "RHI/Public/Shaders/ShaderReflection.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The C++ storage behind a reflected field.
enum class ShaderParameterMemberKind : std::uint8_t
{
	None,
	GraphResource,
	DescriptorTable,
	GpuDescriptor,
	UniformValue,
};

// Resolves a member from its parameter struct; an unset uniform resolves to null.
using ShaderParameterMemberAccessor = const void* (*) (const void* parameters);

struct ShaderParameterStructFieldDesc final
{
	ShaderParameterDesc Parameter;
	ShaderParameterMemberKind MemberKind = ShaderParameterMemberKind::None;
	ShaderParameterMemberAccessor Member = nullptr;
	CookedShaderResourceKind Kind = CookedShaderResourceKind::Unknown;
	CookedShaderResourceDimension Dimension = CookedShaderResourceDimension::Unknown;
	std::uint32_t ValueAlignmentInBytes = 0;
};

struct ShaderParameterValueDesc final
{
	std::string Name;
	std::string HlslType;
	std::uint32_t SizeInBytes = 0;
	ShaderParameterMemberAccessor Member = nullptr;
	std::uint32_t OffsetInBytes = 0;
};

struct ShaderParameterStructDesc final
{
	std::string Name;
	std::vector<ShaderParameterStructFieldDesc> Fields;
	std::vector<ShaderParameterValueDesc> Values;
	std::string AutoParametersName;

	static SPARKLE_RHI_API ShaderParameterStructDesc Build(std::string_view name, std::span<const ShaderParameterStructFieldDesc> fields, std::span<const ShaderParameterValueDesc> values);
};

// Collects the members of one parameter struct in the order the struct declares them.
class SPARKLE_RHI_API ShaderParameterMembers final
{
public:
	// Both return true, so that a struct can add its members while its static members are initialized.
	bool Add(ShaderParameterStructFieldDesc field);
	bool AddValue(ShaderParameterValueDesc value);

	ShaderParameterStructDesc Describe(std::string_view name) const;

private:
	std::vector<ShaderParameterStructFieldDesc> m_fields;
	std::vector<ShaderParameterValueDesc> m_values;
};
