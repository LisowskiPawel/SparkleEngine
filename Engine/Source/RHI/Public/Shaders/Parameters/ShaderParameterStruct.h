#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayout.h"
#include "RHI/Public/Shaders/ShaderReflection.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>
#include <DirectXMath.h>
#include <algorithm>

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
using ShaderParameterMemberAccessor = const void* (*)(const void* parameters);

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
	std::uint32_t OffsetInBytes = 0;
	std::uint32_t SizeInBytes = 0;
	ShaderParameterMemberAccessor Member = nullptr;
};

template <typename T> constexpr const char* GetShaderParameterValueType()
{
	if constexpr (std::is_same_v<T, float>)
	{
		return "float";
	}
	else if constexpr (std::is_same_v<T, std::uint32_t>)
	{
		return "uint";
	}
	else if constexpr (std::is_same_v<T, std::int32_t>)
	{
		return "int";
	}
	else if constexpr (std::is_same_v<T, DirectX::XMFLOAT2>)
	{
		return "float2";
	}
	else if constexpr (std::is_same_v<T, DirectX::XMFLOAT3>)
	{
		return "float3";
	}
	else if constexpr (std::is_same_v<T, DirectX::XMFLOAT4>)
	{
		return "float4";
	}
	else if constexpr (std::is_same_v<T, DirectX::XMFLOAT4X4>)
	{
		return "row_major float4x4";
	}
	else
	{
		static_assert(sizeof(T) == 0, "Unsupported shader parameter value type.");
	}
}

struct ShaderParameterStructDesc final
{
	std::string Name;
	std::vector<ShaderParameterStructFieldDesc> Fields;
	std::vector<ShaderParameterValueDesc> Values;
	std::string AutoParametersName;

	static SPARKLE_RHI_API ShaderParameterStructDesc
	Build(std::string_view name, std::span<const ShaderParameterStructFieldDesc> fields, std::span<const ShaderParameterValueDesc> values);
};

template <typename TParameters> class ShaderParameterDescriptorRegistry final
{
public:
	ShaderParameterDescriptorRegistry() = delete;

	static void AddField(ShaderParameterStructFieldDesc field)
	{
		std::vector<ShaderParameterStructFieldDesc>& fields = MutableFields();
		for (const ShaderParameterStructFieldDesc& existing : fields)
		{
			if (existing.Parameter.Name == field.Parameter.Name)
			{
				throw std::logic_error("Duplicate shader parameter field registration: " + field.Parameter.Name);
			}
		}

		fields.push_back(std::move(field));
	}

	static ShaderParameterStructDesc BuildDescriptor(std::string_view name) { return ShaderParameterStructDesc::Build(name, MutableFields(), MutableValues()); }

	template <typename T> static void AddValue(std::string_view name, ShaderParameterMemberAccessor member)
	{
		auto& values = MutableValues();
		if (std::ranges::any_of(values, [name](const auto& value) { return value.Name == name; }))
		{
			throw std::logic_error("Duplicate shader parameter value: " + std::string(name));
		}
		values.push_back({std::string(name), GetShaderParameterValueType<T>(), 0u, static_cast<std::uint32_t>(sizeof(T)), member});
	}

private:
	static std::vector<ShaderParameterValueDesc>& MutableValues()
	{
		static std::vector<ShaderParameterValueDesc> values;
		return values;
	}

	static std::vector<ShaderParameterStructFieldDesc>& MutableFields()
	{
		static std::vector<ShaderParameterStructFieldDesc> fields;
		return fields;
	}
};

template <typename TParameters> class ShaderParameterDescriptorAutoRegister final
{
public:
	explicit ShaderParameterDescriptorAutoRegister(ShaderParameterStructFieldDesc field) { ShaderParameterDescriptorRegistry<TParameters>::AddField(std::move(field)); }
};

struct Texture2D final
{
};

struct Texture3D final
{
};

struct TextureCube final
{
};

struct RWTexture2D final
{
};

template <typename TResource> struct ShaderParameterResourceTraits;

template <> struct ShaderParameterResourceTraits<Texture2D>
{
	static constexpr CookedShaderResourceKind Kind = CookedShaderResourceKind::Texture;
	static constexpr CookedShaderResourceDimension Dimension = CookedShaderResourceDimension::Texture2D;
};

template <> struct ShaderParameterResourceTraits<Texture3D>
{
	static constexpr CookedShaderResourceKind Kind = CookedShaderResourceKind::Texture;
	static constexpr CookedShaderResourceDimension Dimension = CookedShaderResourceDimension::Texture3D;
};

template <> struct ShaderParameterResourceTraits<TextureCube>
{
	static constexpr CookedShaderResourceKind Kind = CookedShaderResourceKind::Texture;
	static constexpr CookedShaderResourceDimension Dimension = CookedShaderResourceDimension::TextureCube;
};

template <> struct ShaderParameterResourceTraits<RWTexture2D>
{
	static constexpr CookedShaderResourceKind Kind = CookedShaderResourceKind::RWTexture;
	static constexpr CookedShaderResourceDimension Dimension = CookedShaderResourceDimension::Texture2D;
};
