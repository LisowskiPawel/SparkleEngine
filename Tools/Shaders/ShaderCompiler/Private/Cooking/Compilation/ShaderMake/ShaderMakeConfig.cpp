#include "Cooking/Compilation/ShaderMake/ShaderMakeConfig.h"
#include "Cooking/Compilation/ShaderMake/ShaderMakeProducer.h"
#include "Cooking/Compilation/ShaderCompileJob.h"
#include "Compiler/ShaderCompileProfile.h"

#include <format>

static std::string BuildDxcOptions(const ShaderMakeProducer& producer, ShaderMakeOperation operation)
{
	const ShaderCompileRequest& request = producer.Job.Request;
	std::string options = "-HV 2021 -Ges -all_resources_bound";
	if (request.Settings.bTreatWarningsAsErrors)
	{
		options += " -WX";
	}
	const bool bLibrary = IsRayTracingShaderStage(request.Shader.Registration.Stage);
	if (bLibrary)
	{
		options += " -exports ";
		options += request.Shader.Registration.EntryPoint;
		if (IsDxilTarget(request.Target))
		{
			options += " -auto-binding-space 0";
		}
	}
	if (IsDxilTarget(request.Target))
	{
		options += " -Qstrip_reflect";
		if (request.Settings.bStripDebugInfo)
		{
			options += " -Qstrip_debug";
		}
		if (operation == ShaderMakeOperation::Compile)
		{
			options += " -Fre " + producer.Reflection.generic_string();
		}
	}
	else
	{
		if constexpr (bSpirVUseDirectXBufferLayout)
		{
			options += " -fvk-use-dx-layout";
		}
		if constexpr (bSpirVUseUnknownStorageImageFormat)
		{
			options += " -fspv-use-unknown-image-format";
		}
		if (HasShaderFeature(request.CompilerFeatures, ShaderFeatureFlags::UsesInlineRayQuery))
		{
			options += " -fspv-extension=SPV_KHR_ray_query";
		}
		const bool bAccelerationStructure = HasShaderFeature(request.CompilerFeatures, ShaderFeatureFlags::UsesAccelerationStructure);
		if (bLibrary || bAccelerationStructure)
		{
			options += " -fspv-extension=SPV_KHR_ray_tracing";
		}
		if (HasShaderFeature(request.CompilerFeatures, ShaderFeatureFlags::UsesDescriptorIndexing))
		{
			options += " -fspv-extension=SPV_EXT_descriptor_indexing";
		}
	}
	if (request.Settings.bEnableDebugInfo)
	{
		options += IsSpirVTarget(request.Target) ? " -Zi -fspv-debug=vulkan-with-source" : " -Zi -Qsource_in_debug_module";
		if (operation == ShaderMakeOperation::Compile && IsDxilTarget(request.Target))
		{
			options += " -Fd " + producer.Code.parent_path().generic_string() + "/";
		}
	}
	if (operation == ShaderMakeOperation::Preprocess)
	{
		options += " -P -Fi " + producer.Preprocessed.generic_string();
	}
	return options;
}

std::string BuildShaderMakeConfiguration(std::span<const ShaderMakeProducer> producers, ShaderMakeOperation operation)
{
	std::string configuration;
	for (const ShaderMakeProducer& producer : producers)
	{
		const ShaderCompileJob& job = producer.Job;
		const ShaderCompileRequest& request = job.Request;
		const char* profile = GetShaderCompileStagePrefix(request.Shader.Registration.Stage);
		const std::string options = BuildDxcOptions(producer, operation);
		const char* shaderModel = GetShaderNativeTarget(request.Target).ShaderModel;
		configuration += std::format(
		    "{} -T {} -E {} -m {} -O{} -o {} -X \"{}\"\n",
		    producer.Input.generic_string(),
		    profile,
		    request.Shader.Registration.EntryPoint,
		    shaderModel,
		    request.Settings.bEnableOptimizations ? 3 : 0,
		    producer.Code.parent_path().filename().generic_string(),
		    options);
	}
	return configuration;
}

std::vector<std::string> BuildShaderMakeArguments(const ShaderCompileJob& job, std::string configurationPath, std::string compilerPath, std::uint32_t workers, ShaderMakeOperation operation)
{
	const ShaderCompileRequest& request = job.Request;
	std::vector<std::string> arguments{
		"-p",
		IsSpirVTarget(request.Target) ? "SPIRV" : "DXIL",
		"-c",
		std::move(configurationPath),
		"-o",
		operation == ShaderMakeOperation::Preprocess ? "preprocessed" : "out",
		"--sourceDir",
		".",
		"--ignoreConfigDir",
		"--compiler",
		std::move(compilerPath),
		"--binary",
		"--compactProgress",
		"--force",
		"--noRegShifts",
		"--no16bitTypes",
		"--noDefaultSpirvExtensions",
		"--noImplicitDefines",
		"--relativePaths",
		"--retryCount",
		"0",
		"--jobs",
		std::to_string(workers),
		"--vulkanVersion",
		GetShaderNativeTarget(request.Target).VulkanEnvironment
	};
	if (operation == ShaderMakeOperation::Preprocess)
	{
		arguments.insert(arguments.end(), {"--outputExt", ".hlsl"});
	}
	return arguments;
}
