// Registers the engine's shader types, so the cooker and the runtime agree on what exists.

#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Shaders/ResolvedShader.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterStruct.h"

#include <cassert>
#include <span>
#include <string_view>
#include <typeinfo>

struct ShaderRegistrationDesc final
{
	const std::type_info* ShaderType = nullptr;
	ShaderTypeId TypeId = 0;
	std::string_view ShaderName;
	std::string_view SourcePath;
	std::string_view EntryPoint;
	ShaderStage Stage = ShaderStage::Count;
	ShaderFeatureFlags Features = ShaderFeatureFlags::None;
	RayTracingShaderMetadata RayTracing = {};
	const ShaderParameterStructDesc& (*GetParameterStructDescriptor)() = nullptr;
};

class SPARKLE_RHI_API GlobalShaderRegistry final
{
public:
	GlobalShaderRegistry() = delete;

	static void Register(ShaderRegistrationDesc desc);

	// The first query freezes startup registrations in shader type ID order.
	static std::span<const ShaderRegistrationDesc> GetRegistrations() noexcept;

	// Throws when no shader type owns the ID.
	static const ShaderRegistrationDesc& RequireById(ShaderTypeId shaderType);
	static const ShaderRegistrationDesc* FindByType(const std::type_info& shaderType) noexcept;
};

template <typename TShader> class GlobalShader
{
public:
	using ShaderType = TShader;

	static constexpr std::string_view GetShaderName(std::string_view defaultShaderName) noexcept
	{
		constexpr bool bHasShaderName = requires { TShader::kShaderName; };
		if constexpr (bHasShaderName)
		{
			return TShader::kShaderName;
		}

		return defaultShaderName;
	}

	static const ShaderParameterStructDesc& GetParameterStructDescriptor()
	{
		static_assert(requires { typename TShader::Parameters; });
		auto& parameterStructDescriptor = TShader::Parameters::GetShaderParameterStructDescriptor();
		return parameterStructDescriptor;
	}

	static const ShaderRegistrationDesc& GetRegistration() noexcept
	{
		const ShaderRegistrationDesc* const registration = GlobalShaderRegistry::FindByType(typeid(TShader));
		assert(registration != nullptr && "Global shader type must be registered before use.");
		return *registration;
	}

	static constexpr ShaderFeatureFlags GetFeatures() noexcept
	{
		constexpr bool bHasShaderFeatures = requires { TShader::kShaderFeatures; };
		if constexpr (bHasShaderFeatures)
		{
			return TShader::kShaderFeatures;
		}

		return ShaderFeatureFlags::None;
	}

	static constexpr RayTracingShaderMetadata GetRayTracingMetadata() noexcept
	{
		constexpr bool bHasRayTracingMetadata = requires { TShader::kRayTracingMetadata; };
		if constexpr (bHasRayTracingMetadata)
		{
			return TShader::kRayTracingMetadata;
		}

		return {};
	}
};

template <typename TShader> class GlobalShaderAutoRegister final
{
public:
	GlobalShaderAutoRegister(std::string_view shaderName, std::string_view sourcePath, std::string_view entryPoint, ShaderStage stage)
	{
		const std::string_view resolvedName = GlobalShader<TShader>::GetShaderName(shaderName);
		const auto getParameterStructDescriptor = []() -> const ShaderParameterStructDesc& (*) ()
		{
			constexpr bool bHasParameters = requires { typename TShader::Parameters; };
			if constexpr (bHasParameters)
			{
				return &GlobalShader<TShader>::GetParameterStructDescriptor;
			}

			return nullptr;
		}();

		const ShaderRegistrationDesc registration{
			.ShaderType = &typeid(TShader),
			.TypeId = BuildShaderTypeId(resolvedName),
			.ShaderName = resolvedName,
			.SourcePath = sourcePath,
			.EntryPoint = entryPoint,
			.Stage = stage,
			.Features = GlobalShader<TShader>::GetFeatures(),
			.RayTracing = GlobalShader<TShader>::GetRayTracingMetadata(),
			.GetParameterStructDescriptor = getParameterStructDescriptor};

		GlobalShaderRegistry::Register(registration);
	}
};

#define IMPLEMENT_GLOBAL_SHADER(Class, Path, Entry, StageName)                             \
	inline static const ::GlobalShaderAutoRegister<Class> AutoRegisterGlobalShader_##Class \
	{                                                                                      \
		#Class, Path, Entry, ::ShaderStage::StageName                                      \
	}
