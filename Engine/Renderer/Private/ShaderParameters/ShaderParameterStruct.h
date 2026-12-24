#pragma once

// Only the macros use these headers, so unused-include cleanup must not remove them.
#include "FrameGraph/FrameGraphResourceHandle.h" // IWYU pragma: keep
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h" // IWYU pragma: keep
#include "RHI/Public/Shaders/Authoring/ShaderParameterStruct.h"

#include <cstddef>
#include <optional> // IWYU pragma: keep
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

#define BEGIN_SHADER_PARAMETER_STRUCT(StructName, Prefix)                                                                                                                \
	struct StructName                                                                                                                                                    \
	{                                                                                                                                                                    \
		using ThisShaderParameterStruct = StructName;                                                                                                                    \
		static const ::ShaderParameterStructDescriptor& GetShaderParameterStructDescriptor()                                                                             \
		{                                                                                                                                                                \
			static const auto descriptor = ::ShaderParameterDescriptorRegistry<ThisShaderParameterStruct>::BuildDescriptor(sizeof(#Prefix) > 1 ? #Prefix : #StructName); \
			return descriptor;                                                                                                                                           \
		}

#define SPARKLE_SHADER_PARAMETER_FIELD(Name) static_cast<const ThisShaderParameterStruct*>(parameters)->Name

#define SPARKLE_SHADER_PARAMETER_ACCESSOR(Field, Address)           \
	static const void* GetParameter_##Field(const void* parameters) \
	{                                                               \
		return Address;                                             \
	}

#define SHADER_PARAMETER(ValueType, Name)                                                                                 \
	ValueType Name{};                                                                                                     \
	SPARKLE_SHADER_PARAMETER_ACCESSOR(Name, &SPARKLE_SHADER_PARAMETER_FIELD(Name))                                        \
	inline static const bool AutoRegisterValue_##Name = []                                                                \
	{                                                                                                                     \
		::ShaderParameterDescriptorRegistry<ThisShaderParameterStruct>::AddValue<ValueType>(#Name, &GetParameter_##Name); \
		return true;                                                                                                      \
	}();

#define SPARKLE_REGISTER_REFLECTED_FIELD(Field, Semantic, ResourceKind, ResourceDimension, Count, Size, Alignment, StorageKind, Address) \
	SPARKLE_SHADER_PARAMETER_ACCESSOR(Field, Address)                                                                                    \
	inline static const ::ShaderParameterDescriptorAutoRegister<ThisShaderParameterStruct> AutoRegisterParameter_##Field{                \
	    {.Parameter =                                                                                                                    \
	            {.Name = #Field,                                                                                                         \
	                .Kind = ::ShaderParameterSemanticTraits<Semantic>::Kind,                                                             \
	                .ResourceDomain = ::ShaderParameterSemanticTraits<Semantic>::ResourceDomain,                                         \
	                .Access = ::ShaderParameterSemanticTraits<Semantic>::Access,                                                         \
	                .Visibility = ::ShaderStageVisibility::None,                                                                         \
	                .ArrayCount = Count,                                                                                                 \
	                .ValueSizeInBytes = Size},                                                                                           \
	        .MemberKind = ::ShaderParameterMemberKind::StorageKind,                                                                      \
	        .Member = &GetParameter_##Field,                                                                                             \
	        .Kind = ResourceKind,                                                                                                        \
	        .Dimension = ResourceDimension,                                                                                              \
	        .ValueAlignmentInBytes = Alignment}};

#define SPARKLE_REGISTER_GRAPH_RESOURCE(Field, Semantic, ResourceKind, ResourceDimension) \
	SPARKLE_REGISTER_REFLECTED_FIELD(                                                     \
	    Field,                                                                            \
	    Semantic,                                                                         \
	    ResourceKind,                                                                     \
	    ResourceDimension,                                                                \
	    1u,                                                                               \
	    0u,                                                                               \
	    0u,                                                                               \
	    GraphResource,                                                                    \
	    static_cast<const ::FrameGraphResourceHandle*>(&SPARKLE_SHADER_PARAMETER_FIELD(Field)))

#define SHADER_PARAMETER_CBUFFER(UniformType, Name)                                                                                          \
	static_assert(::bIsSupportedShaderUniformV<UniformType>, "Uniform buffers are limited to shared globals and existing per-object data."); \
	std::optional<UniformType> Name;                                                                                                         \
	SPARKLE_REGISTER_REFLECTED_FIELD(                                                                                                        \
	    Name,                                                                                                                                \
	    ::UniformData<UniformType>,                                                                                                          \
	    ::CookedShaderResourceKind::ConstantBuffer,                                                                                          \
	    ::CookedShaderResourceDimension::Buffer,                                                                                             \
	    1u,                                                                                                                                  \
	    sizeof(UniformType),                                                                                                                 \
	    alignof(UniformType),                                                                                                                \
	    UniformValue,                                                                                                                        \
	    SPARKLE_SHADER_PARAMETER_FIELD(Name) ? &*SPARKLE_SHADER_PARAMETER_FIELD(Name) : nullptr)

#define SHADER_PARAMETER_TEXTURE_SRV(ResourceType, Name)                                                         \
	static_assert(::ShaderParameterResourceTraits<::ResourceType>::Kind == ::CookedShaderResourceKind::Texture); \
	::FrameGraphTextureHandle Name{};                                                                            \
	SPARKLE_REGISTER_GRAPH_RESOURCE(Name, ::ReadTexture, ::CookedShaderResourceKind::Texture, ::ShaderParameterResourceTraits<::ResourceType>::Dimension)

#define SHADER_PARAMETER_TEXTURE_SRV_ARRAY(ResourceType, Name, Count)                          \
	static_assert(Count > 0u, "Shader texture descriptor tables require at least one entry."); \
	::RhiDescriptorTableHandle Name{};                                                         \
	SPARKLE_REGISTER_REFLECTED_FIELD(                                                          \
	    Name,                                                                                  \
	    ::ReadTexture,                                                                         \
	    ::ShaderParameterResourceTraits<::ResourceType>::Kind,                                 \
	    ::ShaderParameterResourceTraits<::ResourceType>::Dimension,                            \
	    Count,                                                                                 \
	    0u,                                                                                    \
	    0u,                                                                                    \
	    DescriptorTable,                                                                       \
	    &SPARKLE_SHADER_PARAMETER_FIELD(Name))

#define SHADER_PARAMETER_TEXTURE_UAV(ResourceType, Name)                                                           \
	static_assert(::ShaderParameterResourceTraits<::ResourceType>::Kind == ::CookedShaderResourceKind::RWTexture); \
	::FrameGraphTextureHandle Name{};                                                                              \
	SPARKLE_REGISTER_GRAPH_RESOURCE(Name, ::RWTexture, ::CookedShaderResourceKind::RWTexture, ::ShaderParameterResourceTraits<::ResourceType>::Dimension)

#define SHADER_PARAMETER_BUFFER_SRV(ValueType, Name) \
	::FrameGraphBufferHandle Name{};                 \
	SPARKLE_REGISTER_GRAPH_RESOURCE(Name, ::ReadBuffer, ::CookedShaderResourceKind::StructuredBuffer, ::CookedShaderResourceDimension::Buffer)

#define SHADER_PARAMETER_EXTERNAL_BUFFER_SRV(Name)    \
	::RhiGpuDescriptorHandle Name{};                  \
	SPARKLE_REGISTER_REFLECTED_FIELD(                 \
	    Name,                                         \
	    ::ReadBuffer,                                 \
	    ::CookedShaderResourceKind::StructuredBuffer, \
	    ::CookedShaderResourceDimension::Buffer,      \
	    1u,                                           \
	    0u,                                           \
	    0u,                                           \
	    GpuDescriptor,                                \
	    &SPARKLE_SHADER_PARAMETER_FIELD(Name))

#define SHADER_PARAMETER_BUFFER_UAV(ValueType, Name) \
	::FrameGraphBufferHandle Name{};                 \
	SPARKLE_REGISTER_GRAPH_RESOURCE(Name, ::RWBuffer, ::CookedShaderResourceKind::RWStructuredBuffer, ::CookedShaderResourceDimension::Buffer)

#define SHADER_PARAMETER_STATIC_SAMPLER(Field, ...)                                                                       \
	inline static const ::ShaderParameterDescriptorAutoRegister<ThisShaderParameterStruct> AutoRegisterParameter_##Field{ \
	    {.Parameter =                                                                                                     \
	            {.Name = #Field,                                                                                          \
	                .Kind = ::ShaderParameterSemanticKind::SamplerSet,                                                    \
	                .ResourceDomain = ::ShaderParameterSemanticTraits<::SamplerSet>::ResourceDomain,                      \
	                .Access = ::ShaderParameterSemanticTraits<::SamplerSet>::Access,                                      \
	                .Visibility = ::ShaderStageVisibility::None,                                                          \
	                .Sampler = __VA_ARGS__},                                                                              \
	        .Kind = ::CookedShaderResourceKind::Sampler}};

#define SHADER_PARAMETER_ACCELERATION_STRUCTURE(Name) \
	::FrameGraphAccelerationStructureHandle Name{};   \
	SPARKLE_REGISTER_GRAPH_RESOURCE(Name, ::AccelerationStructure, ::CookedShaderResourceKind::AccelerationStructure, ::CookedShaderResourceDimension::Unknown)

#define END_SHADER_PARAMETER_STRUCT() \
	}                                 \
	;
