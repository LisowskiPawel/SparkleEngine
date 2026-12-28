// The macros a shader class declares its parameters with: each adds a member and describes it to shader reflection.

#pragma once

// Only the macros use these headers, so unused-include cleanup must not remove them.
#include "FrameGraph/FrameGraphResourceHandle.h" // IWYU pragma: keep
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h" // IWYU pragma: keep
#include "RHI/Public/Shaders/Parameters/ShaderParameterStruct.h"

#include <cstdint>
#include <optional> // IWYU pragma: keep

// The resource types the texture macros name, as HLSL spells them.
inline constexpr CookedShaderResourceDimension Texture2D = CookedShaderResourceDimension::Texture2D;
inline constexpr CookedShaderResourceDimension RWTexture2D = CookedShaderResourceDimension::Texture2D;

// Each describes one member; the shader stages that see it follow from the shader that uses the struct.
ShaderParameterStructFieldDesc DescribeShaderResource(
	const char* name,
	ShaderParameterMemberKind memberKind,
	CookedShaderResourceKind kind,
	CookedShaderResourceDimension dimension,
	ShaderParameterMemberAccessor member,
	std::uint32_t arrayCount = 1u);
ShaderParameterStructFieldDesc DescribeShaderUniform(const char* name, ShaderParameterMemberAccessor member, std::uint32_t sizeInBytes, std::uint32_t alignmentInBytes);
ShaderParameterStructFieldDesc DescribeShaderStaticSampler(const char* name, const RhiSamplerDesc& sampler);

// The unnamed argument only selects the overload; a value type becomes usable in shader parameters by adding one.
ShaderParameterValueDesc DescribeShaderValue(const char* name, float, ShaderParameterMemberAccessor member);
ShaderParameterValueDesc DescribeShaderValue(const char* name, std::uint32_t, ShaderParameterMemberAccessor member);

// The parameters of a struct that inherits another's. The base must be its only one, so both start at the same address.
ShaderParameterStructDesc ExtendShaderParameterStruct(const ShaderParameterStructDesc& base, const ShaderParameterStructDesc& extension);

#define BEGIN_SHADER_PARAMETER_STRUCT(StructName, Prefix)                                                                                            \
	struct StructName                                                                                                                                \
	{                                                                                                                                                \
		using ThisShaderParameterStruct = StructName;                                                                                                \
		static ::ShaderParameterMembers& GetShaderParameterMembers()                                                                                 \
		{                                                                                                                                            \
			static ::ShaderParameterMembers members;                                                                                                 \
			return members;                                                                                                                          \
		}                                                                                                                                            \
		static const ::ShaderParameterStructDesc& GetShaderParameterStructDescriptor()                                                               \
		{                                                                                                                                            \
			static const ::ShaderParameterStructDesc descriptor = GetShaderParameterMembers().Describe(sizeof(#Prefix) > 1 ? #Prefix : #StructName); \
			return descriptor;                                                                                                                       \
		}

// A parameter struct that starts with the parameters several shaders share.
#define BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(StructName, Prefix, BaseStruct)                                                                                                                     \
	struct StructName : BaseStruct                                                                                                                                                                \
	{                                                                                                                                                                                             \
		using ThisShaderParameterStruct = StructName;                                                                                                                                             \
		static ::ShaderParameterMembers& GetShaderParameterMembers()                                                                                                                              \
		{                                                                                                                                                                                         \
			static ::ShaderParameterMembers members;                                                                                                                                              \
			return members;                                                                                                                                                                       \
		}                                                                                                                                                                                         \
		static const ::ShaderParameterStructDesc& GetShaderParameterStructDescriptor()                                                                                                            \
		{                                                                                                                                                                                         \
			static const ::ShaderParameterStructDesc descriptor = ::ExtendShaderParameterStruct(BaseStruct::GetShaderParameterStructDescriptor(), GetShaderParameterMembers().Describe(#Prefix)); \
			return descriptor;                                                                                                                                                                    \
		}

#define END_SHADER_PARAMETER_STRUCT() \
	}                                 \
	;

// Every member macro adds the member, a way to find it in a struct of unknown type, and its description.

#define SHADER_PARAMETER(ValueType, Name)                                        \
	ValueType Name{};                                                            \
	static const void* Find##Name(const void* parameters)                        \
	{                                                                            \
		return &static_cast<const ThisShaderParameterStruct*>(parameters)->Name; \
	}                                                                            \
	inline static const bool bAdded##Name = GetShaderParameterMembers().AddValue(::DescribeShaderValue(#Name, ValueType{}, &Find##Name));

// An unset uniform is not found, which binding reports.
#define SHADER_PARAMETER_CBUFFER(UniformType, Name)                                                                \
	std::optional<UniformType> Name;                                                                               \
	static const void* Find##Name(const void* parameters)                                                          \
	{                                                                                                              \
		const std::optional<UniformType>& value = static_cast<const ThisShaderParameterStruct*>(parameters)->Name; \
		return value ? &*value : nullptr;                                                                          \
	}                                                                                                              \
	inline static const bool bAdded##Name = GetShaderParameterMembers().Add(::DescribeShaderUniform(#Name, &Find##Name, sizeof(UniformType), alignof(UniformType)));

#define SHADER_PARAMETER_TEXTURE_SRV(ResourceType, Name)                         \
	::FrameGraphTextureHandle Name{};                                            \
	static const void* Find##Name(const void* parameters)                        \
	{                                                                            \
		return &static_cast<const ThisShaderParameterStruct*>(parameters)->Name; \
	}                                                                            \
	inline static const bool bAdded##Name = GetShaderParameterMembers().Add(     \
		::DescribeShaderResource(#Name, ::ShaderParameterMemberKind::GraphResource, ::CookedShaderResourceKind::Texture, ::ResourceType, &Find##Name));

#define SHADER_PARAMETER_TEXTURE_UAV(ResourceType, Name)                         \
	::FrameGraphTextureHandle Name{};                                            \
	static const void* Find##Name(const void* parameters)                        \
	{                                                                            \
		return &static_cast<const ThisShaderParameterStruct*>(parameters)->Name; \
	}                                                                            \
	inline static const bool bAdded##Name = GetShaderParameterMembers().Add(     \
		::DescribeShaderResource(#Name, ::ShaderParameterMemberKind::GraphResource, ::CookedShaderResourceKind::RWTexture, ::ResourceType, &Find##Name));

// A table of textures the pass binds itself, such as the material textures of one draw.
#define SHADER_PARAMETER_TEXTURE_SRV_ARRAY(ResourceType, Name, Count)            \
	::RhiDescriptorTableHandle Name{};                                           \
	static const void* Find##Name(const void* parameters)                        \
	{                                                                            \
		return &static_cast<const ThisShaderParameterStruct*>(parameters)->Name; \
	}                                                                            \
	inline static const bool bAdded##Name = GetShaderParameterMembers().Add(     \
		::DescribeShaderResource(#Name, ::ShaderParameterMemberKind::DescriptorTable, ::CookedShaderResourceKind::Texture, ::ResourceType, &Find##Name, Count));

#define SHADER_PARAMETER_BUFFER_SRV(ValueType, Name)                             \
	::FrameGraphBufferHandle Name{};                                             \
	static const void* Find##Name(const void* parameters)                        \
	{                                                                            \
		return &static_cast<const ThisShaderParameterStruct*>(parameters)->Name; \
	}                                                                            \
	inline static const bool bAdded##Name = GetShaderParameterMembers().Add(     \
		::DescribeShaderResource(#Name, ::ShaderParameterMemberKind::GraphResource, ::CookedShaderResourceKind::StructuredBuffer, ::CookedShaderResourceDimension::Buffer, &Find##Name));

#define SHADER_PARAMETER_BUFFER_UAV(ValueType, Name)                             \
	::FrameGraphBufferHandle Name{};                                             \
	static const void* Find##Name(const void* parameters)                        \
	{                                                                            \
		return &static_cast<const ThisShaderParameterStruct*>(parameters)->Name; \
	}                                                                            \
	inline static const bool bAdded##Name = GetShaderParameterMembers().Add(     \
		::DescribeShaderResource(#Name, ::ShaderParameterMemberKind::GraphResource, ::CookedShaderResourceKind::RWStructuredBuffer, ::CookedShaderResourceDimension::Buffer, &Find##Name));

// A buffer view the pass binds itself, outside the graph's resource tracking.
#define SHADER_PARAMETER_EXTERNAL_BUFFER_SRV(Name)                               \
	::RhiGpuDescriptorHandle Name{};                                             \
	static const void* Find##Name(const void* parameters)                        \
	{                                                                            \
		return &static_cast<const ThisShaderParameterStruct*>(parameters)->Name; \
	}                                                                            \
	inline static const bool bAdded##Name = GetShaderParameterMembers().Add(     \
		::DescribeShaderResource(#Name, ::ShaderParameterMemberKind::GpuDescriptor, ::CookedShaderResourceKind::StructuredBuffer, ::CookedShaderResourceDimension::Buffer, &Find##Name));

#define SHADER_PARAMETER_ACCELERATION_STRUCTURE(Name)                            \
	::FrameGraphAccelerationStructureHandle Name{};                              \
	static const void* Find##Name(const void* parameters)                        \
	{                                                                            \
		return &static_cast<const ThisShaderParameterStruct*>(parameters)->Name; \
	}                                                                            \
	inline static const bool bAdded##Name = GetShaderParameterMembers().Add(     \
		::DescribeShaderResource(#Name, ::ShaderParameterMemberKind::GraphResource, ::CookedShaderResourceKind::AccelerationStructure, ::CookedShaderResourceDimension::Unknown, &Find##Name));

// The sampler is part of the shader's layout, so the struct holds no member for it.
#define SHADER_PARAMETER_STATIC_SAMPLER(Name, ...) inline static const bool bAdded##Name = GetShaderParameterMembers().Add(::DescribeShaderStaticSampler(#Name, __VA_ARGS__));
