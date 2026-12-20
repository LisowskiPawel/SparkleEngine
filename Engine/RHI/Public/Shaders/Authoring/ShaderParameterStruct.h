#pragma once

#include "../../RHIAPI.h"
#include "../../ShaderParameters/PassParameterLayout.h"
#include "../ShaderReflection.h"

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

struct ShaderParameterStructFieldDescriptor final
{
	std::string Name;
	CookedShaderResourceKind Kind = CookedShaderResourceKind::Unknown;
	CookedShaderResourceDimension Dimension = CookedShaderResourceDimension::Unknown;
	ShaderParameterSemanticKind SemanticKind = ShaderParameterSemanticKind::ReadTexture;
	ShaderParameterResourceDomain ResourceDomain = ShaderParameterResourceDomain::None;
	ShaderParameterAccess Access = ShaderParameterAccess::None;
	ShaderStageVisibility Visibility = ShaderStageVisibility::None;
	std::uint32_t ArrayCount = 1;
	std::uint32_t ValueSizeInBytes = 0;
	std::uint32_t ValueAlignmentInBytes = 0;
	std::uint64_t ValueLayoutHash = 0;
	bool bReflected = true;
	bool bBindSamplerTable = false;
};

struct ShaderParameterValueDescriptor final
{
	std::string Name;
	std::string HlslType;
	std::uint32_t OffsetInBytes = 0;
	std::uint32_t SizeInBytes = 0;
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

struct ShaderParameterStructDescriptor final
{
	std::string Name;
	std::vector<ShaderParameterStructFieldDescriptor> Fields;
	std::vector<ShaderParameterValueDescriptor> Values;
	std::string AutoParametersName;

	static SPARKLE_RHI_API ShaderParameterStructDescriptor
	Build(std::string_view name, std::span<const ShaderParameterStructFieldDescriptor> fields, std::span<const ShaderParameterValueDescriptor> values);

	bool IsEmpty() const noexcept { return Fields.empty(); }
};

template <typename TParameters> class ShaderParameterDescriptorRegistry final
{
public:
	ShaderParameterDescriptorRegistry() = delete;

	static void AddField(ShaderParameterStructFieldDescriptor field)
	{
		std::vector<ShaderParameterStructFieldDescriptor>& fields = MutableFields();
		for (const ShaderParameterStructFieldDescriptor& existing : fields)
		{
			if (existing.Name == field.Name)
			{
				throw std::logic_error("Duplicate shader parameter field registration: " + field.Name);
			}
		}

		fields.push_back(std::move(field));
	}

	static ShaderParameterStructDescriptor BuildDescriptor(std::string_view name) { return ShaderParameterStructDescriptor::Build(name, MutableFields(), MutableValues()); }

	template <typename T> static void AddValue(std::string_view name)
	{
		auto& values = MutableValues();
		if (std::ranges::any_of(values, [name](const auto& value) { return value.Name == name; }))
		{
			throw std::logic_error("Duplicate shader parameter value: " + std::string(name));
		}
		values.push_back({std::string(name), GetShaderParameterValueType<T>(), 0u, static_cast<std::uint32_t>(sizeof(T))});
	}

private:
	static std::vector<ShaderParameterValueDescriptor>& MutableValues()
	{
		static std::vector<ShaderParameterValueDescriptor> values;
		return values;
	}

	static std::vector<ShaderParameterStructFieldDescriptor>& MutableFields()
	{
		static std::vector<ShaderParameterStructFieldDescriptor> fields;
		return fields;
	}
};

template <typename TParameters> class ShaderParameterDescriptorAutoRegister final
{
public:
	explicit ShaderParameterDescriptorAutoRegister(ShaderParameterStructFieldDescriptor field) { ShaderParameterDescriptorRegistry<TParameters>::AddField(std::move(field)); }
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
