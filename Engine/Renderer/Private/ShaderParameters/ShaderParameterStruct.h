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

template <typename TResource> struct ShaderTextureSRVField;

template <> struct ShaderTextureSRVField<Texture2D>
{
	using Type = ShaderTexture2D<>;
};

template <> struct ShaderTextureSRVField<Texture3D>
{
	using Type = ShaderTexture3D<>;
};

template <> struct ShaderTextureSRVField<TextureCube>
{
	using Type = ShaderTextureCube<>;
};

template <typename TResource> struct ShaderTextureUAVField;

template <> struct ShaderTextureUAVField<RWTexture2D>
{
	using Type = ShaderRWTexture2D<>;
};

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

#define SPARKLE_REGISTER_REFLECTED_FIELD(Field, ResourceKind, ResourceDimension, Size, Alignment)                         \
	inline static const ::ShaderParameterDescriptorAutoRegister<ThisShaderParameterStruct> AutoRegisterParameter_##Field{ \
	    {.Parameter = {                                                                                                  \
	         .Name = #Field,                                                                                            \
	         .Kind = ::ShaderParameterSemanticTraits<typename decltype(Field)::Semantic>::Kind,                         \
	         .ResourceDomain = ::ShaderParameterSemanticTraits<typename decltype(Field)::Semantic>::ResourceDomain,     \
	         .Access = ::ShaderParameterSemanticTraits<typename decltype(Field)::Semantic>::Access,                     \
	         .Visibility = ::ShaderStageVisibility::None,                                                               \
	         .ArrayCount = decltype(Field)::FieldArrayCount,                                                             \
	         .ValueSizeInBytes = Size},                                                                                 \
	        .Kind = ResourceKind,                                                                                         \
	        .Dimension = ResourceDimension,                                                                               \
	        .ValueAlignmentInBytes = Alignment}};                                                                         \
	SPARKLE_REGISTER_GRAPH_SHADER_PARAMETER(Field, ::ShaderStageVisibility::All);

#define SHADER_PARAMETER_CBUFFER(UniformType, Name)                                                                                          \
	static_assert(::bIsSupportedShaderUniformV<UniformType>, "Uniform buffers are limited to shared globals and existing per-object data."); \
	::ShaderUniform<UniformType> Name{};                                                                                                     \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::CookedShaderResourceKind::ConstantBuffer, ::CookedShaderResourceDimension::Buffer, sizeof(UniformType), alignof(UniformType))

#define SHADER_PARAMETER_TEXTURE_SRV(ResourceType, Name)           \
	typename ::ShaderTextureSRVField<::ResourceType>::Type Name{}; \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::ShaderParameterResourceTraits<::ResourceType>::Kind, ::ShaderParameterResourceTraits<::ResourceType>::Dimension, 0u, 0u)

#define SHADER_PARAMETER_EXTERNAL_TEXTURE_SRV(ResourceType, Name) \
	::ShaderTexture2DSRV Name{};                                  \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::ShaderParameterResourceTraits<::ResourceType>::Kind, ::ShaderParameterResourceTraits<::ResourceType>::Dimension, 0u, 0u)

#define SHADER_PARAMETER_TEXTURE_SRV_ARRAY(ResourceType, Name, Count) \
	::ShaderTexture2DTableSRV<Count> Name{};                          \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::ShaderParameterResourceTraits<::ResourceType>::Kind, ::ShaderParameterResourceTraits<::ResourceType>::Dimension, 0u, 0u)

#define SHADER_PARAMETER_TEXTURE_UAV(ResourceType, Name)           \
	typename ::ShaderTextureUAVField<::ResourceType>::Type Name{}; \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::ShaderParameterResourceTraits<::ResourceType>::Kind, ::ShaderParameterResourceTraits<::ResourceType>::Dimension, 0u, 0u)

#define SHADER_PARAMETER_BUFFER_SRV(ValueType, Name) \
	::ShaderBuffer<ValueType> Name{};                \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::CookedShaderResourceKind::StructuredBuffer, ::CookedShaderResourceDimension::Buffer, 0u, 0u)

#define SHADER_PARAMETER_EXTERNAL_BUFFER_SRV(Name) \
	::ShaderBufferDescriptorSRV Name{};            \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::CookedShaderResourceKind::StructuredBuffer, ::CookedShaderResourceDimension::Buffer, 0u, 0u)

#define SHADER_PARAMETER_BUFFER_UAV(ValueType, Name) \
	::ShaderRWBuffer<ValueType> Name{};              \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::CookedShaderResourceKind::RWStructuredBuffer, ::CookedShaderResourceDimension::Buffer, 0u, 0u)

#define SHADER_PARAMETER_SHARED_SAMPLER(Name) \
	::ShaderSamplerSet Name{};                \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::CookedShaderResourceKind::Sampler, ::CookedShaderResourceDimension::Unknown, 0u, 0u)

#define SHADER_PARAMETER_ACCELERATION_STRUCTURE(Name) \
	::ShaderAccelerationStructure Name{};             \
	SPARKLE_REGISTER_REFLECTED_FIELD(Name, ::CookedShaderResourceKind::AccelerationStructure, ::CookedShaderResourceDimension::Unknown, 0u, 0u)

#define SHADER_PARAMETER_RENDER_TARGET(Name) \
	::ShaderRenderTarget Name{};             \
	SPARKLE_REGISTER_GRAPH_SHADER_PARAMETER(Name, ::ShaderStageVisibility::AllGraphics);

#define SHADER_PARAMETER_DEPTH_TARGET(Name) \
	::ShaderDepthTarget Name{};             \
	SPARKLE_REGISTER_GRAPH_SHADER_PARAMETER(Name, ::ShaderStageVisibility::AllGraphics);

#define END_SHADER_PARAMETER_STRUCT() \
	}                                 \
	;
