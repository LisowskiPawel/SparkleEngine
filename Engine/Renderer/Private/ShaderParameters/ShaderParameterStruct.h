#pragma once

#if defined(SPARKLE_SHADER_CONTRACTS_ONLY)
#include "ShaderParameterFields.h"
#else
#include "ShaderParameterStructBuilder.h"
#endif
#include "RHI/Public/Shaders/Authoring/ShaderParameterStruct.h"

#include <cstddef>
#include <type_traits>

struct FrameUniformData;
struct ViewUniformData;
struct ViewCameraUniformData;
struct ViewTemporalUniformData;
struct SceneLightingUniformData;
struct SkyUniformData;

template <typename T> inline constexpr bool bIsSupportedShaderUniformV = std::disjunction_v<
	std::is_same<T, FrameUniformData>,
	std::is_same<T, ViewUniformData>,
	std::is_same<T, ViewCameraUniformData>,
	std::is_same<T, ViewTemporalUniformData>,
	std::is_same<T, SceneLightingUniformData>,
	std::is_same<T, SkyUniformData>>;

#define BEGIN_SHADER_PARAMETER_STRUCT(StructName, Prefix)                                                                                        \
	struct StructName                                                                                                                            \
	{                                                                                                                                            \
		using ThisShaderParameterStruct = StructName;                                                                                            \
		static const ::ShaderParameterStructDescriptor& GetShaderParameterStructDescriptor()                                                     \
		{                                                                                                                                        \
			static const auto descriptor =                                                                                                       \
			    ::ShaderParameterDescriptorRegistry<ThisShaderParameterStruct>::BuildDescriptor(sizeof(#Prefix) > 1 ? #Prefix : #StructName);    \
			return descriptor;                                                                                                                   \
		}

#if defined(SPARKLE_SHADER_CONTRACTS_ONLY)
#define SPARKLE_REGISTER_GRAPH_SHADER_PARAMETER(Name, Visibility)
#else
#define SPARKLE_REGISTER_GRAPH_SHADER_PARAMETER(Name, Visibility) \
	  inline static const ::ShaderParameterFieldAutoRegister<ThisShaderParameterStruct, decltype(Name)> AutoRegisterGraphParameter_##Name { #Name, &ThisShaderParameterStruct::Name, Visibility }

#endif

#if defined(SPARKLE_SHADER_CONTRACTS_ONLY)
#define SPARKLE_REGISTER_SHADER_VALUE(Name)
#else
#define SPARKLE_REGISTER_SHADER_VALUE(Name) \
	  inline static const ::ShaderParameterValueAutoRegister<ThisShaderParameterStruct, decltype(Name)> AutoRegisterValueField_##Name{#Name, &ThisShaderParameterStruct::Name};
#endif

#define SHADER_PARAMETER(ValueType, Name)                                                           \
	ValueType Name{};                                                                               \
	inline static const bool AutoRegisterValue_##Name = []                                          \
	{                                                                                               \
		::ShaderParameterDescriptorRegistry<ThisShaderParameterStruct>::AddValue<ValueType>(#Name); \
		return true;                                                                                \
	}();                                                                                            \
	SPARKLE_REGISTER_SHADER_VALUE(Name)

#define SPARKLE_REGISTER_REFLECTED_FIELD(Field, Semantic, ResourceKind, ResourceDimension, Count, Size, Alignment)        \
	inline static const ::ShaderParameterDescriptorAutoRegister<ThisShaderParameterStruct> AutoRegisterParameter_##Field{ \
	    {.Parameter =                                                                                                     \
	            {.Name = #Field,                                                                                          \
	                .Kind = ::ShaderParameterSemanticTraits<Semantic>::Kind,                                              \
	                .ResourceDomain = ::ShaderParameterSemanticTraits<Semantic>::ResourceDomain,                          \
	                .Access = ::ShaderParameterSemanticTraits<Semantic>::Access,                                          \
	                .Visibility = ::ShaderStageVisibility::None,                                                          \
	                .ArrayCount = Count,                                                                                  \
	                .ValueSizeInBytes = Size},                                                                            \
	        .Kind = ResourceKind,                                                                                         \
	        .Dimension = ResourceDimension,                                                                               \
	        .ValueAlignmentInBytes = Alignment}};                                                                         \
	SPARKLE_REGISTER_GRAPH_SHADER_PARAMETER(Field, ::ShaderStageVisibility::All);

#define SHADER_PARAMETER_CBUFFER(UniformType, Name)                                                                                          \
	static_assert(::bIsSupportedShaderUniformV<UniformType>, "Uniform buffers are limited to shared globals and existing per-object data."); \
	::ShaderUniform<UniformType> Name{};                                                                                                     \
	SPARKLE_REGISTER_REFLECTED_FIELD(                                                                                                        \
	    Name,                                                                                                                                \
	    ::UniformData<UniformType>,                                                                                                          \
	    ::CookedShaderResourceKind::ConstantBuffer,                                                                                          \
	    ::CookedShaderResourceDimension::Buffer,                                                                                             \
	    1u,                                                                                                                                  \
	    sizeof(UniformType),                                                                                                                 \
	    alignof(UniformType))

#define SHADER_PARAMETER_TEXTURE_SRV(ResourceType, Name)                                                         \
	static_assert(::ShaderParameterResourceTraits<::ResourceType>::Kind == ::CookedShaderResourceKind::Texture); \
	::FrameGraphTextureHandle Name{};                                                                            \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::ReadTexture, ::ShaderParameterResourceTraits<::ResourceType>::Kind, ::ShaderParameterResourceTraits<::ResourceType>::Dimension, 1u, 0u, 0u)

#define SHADER_PARAMETER_EXTERNAL_TEXTURE_SRV(ResourceType, Name) \
	::RhiDescriptorTableBinding Name{};                           \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::ReadTexture, ::ShaderParameterResourceTraits<::ResourceType>::Kind, ::ShaderParameterResourceTraits<::ResourceType>::Dimension, 1u, 0u, 0u)

#define SHADER_PARAMETER_TEXTURE_SRV_ARRAY(ResourceType, Name, Count)                          \
	static_assert(Count > 0u, "Shader texture descriptor tables require at least one entry."); \
	::RhiDescriptorTableBinding Name{};                                                        \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::ReadTexture, ::ShaderParameterResourceTraits<::ResourceType>::Kind, ::ShaderParameterResourceTraits<::ResourceType>::Dimension, Count, 0u, 0u)

#define SHADER_PARAMETER_TEXTURE_UAV(ResourceType, Name)                                                           \
	static_assert(::ShaderParameterResourceTraits<::ResourceType>::Kind == ::CookedShaderResourceKind::RWTexture); \
	::FrameGraphTextureHandle Name{};                                                                              \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::RWTexture, ::ShaderParameterResourceTraits<::ResourceType>::Kind, ::ShaderParameterResourceTraits<::ResourceType>::Dimension, 1u, 0u, 0u)

#define SHADER_PARAMETER_BUFFER_SRV(ValueType, Name) \
	::FrameGraphBufferHandle Name{};                 \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::ReadBuffer, ::CookedShaderResourceKind::StructuredBuffer, ::CookedShaderResourceDimension::Buffer, 1u, 0u, 0u)

#define SHADER_PARAMETER_EXTERNAL_BUFFER_SRV(Name) \
	::RhiGpuDescriptorHandle Name{};               \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::ReadBuffer, ::CookedShaderResourceKind::StructuredBuffer, ::CookedShaderResourceDimension::Buffer, 1u, 0u, 0u)

#define SHADER_PARAMETER_BUFFER_UAV(ValueType, Name) \
	::FrameGraphBufferHandle Name{};                 \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::RWBuffer, ::CookedShaderResourceKind::RWStructuredBuffer, ::CookedShaderResourceDimension::Buffer, 1u, 0u, 0u)

#define SHADER_PARAMETER_STATIC_SAMPLER(Field, ...)                                                                               \
	inline static const ::ShaderParameterDescriptorAutoRegister<ThisShaderParameterStruct> AutoRegisterParameter_##Field{       \
	    {.Parameter = {.Name = #Field,                                                                                          \
	         .Kind = ::ShaderParameterSemanticKind::SamplerSet,                                                                 \
	         .ResourceDomain = ::ShaderParameterSemanticTraits<::SamplerSet>::ResourceDomain,                                   \
	         .Access = ::ShaderParameterSemanticTraits<::SamplerSet>::Access,                                                   \
	         .Visibility = ::ShaderStageVisibility::None,                                                                       \
	         .Sampler = __VA_ARGS__},                                                                                           \
	        .Kind = ::CookedShaderResourceKind::Sampler}};

#define SHADER_PARAMETER_ACCELERATION_STRUCTURE(Name) \
	::FrameGraphAccelerationStructureHandle Name{};   \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::AccelerationStructure, ::CookedShaderResourceKind::AccelerationStructure, ::CookedShaderResourceDimension::Unknown, 1u, 0u, 0u)

#define END_SHADER_PARAMETER_STRUCT() \
	}                                 \
	;
