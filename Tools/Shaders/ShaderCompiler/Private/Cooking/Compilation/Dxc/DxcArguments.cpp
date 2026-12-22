#include "Cooking/Compilation/Dxc/DxcArguments.h"

#include "Compiler/ShaderCompileProfile.h"
#include "Cooking/Compilation/Dxc/DxcProducer.h"
#include "Cooking/Compilation/ShaderCompileJob.h"

std::vector<std::string> BuildDxcArguments(const DxcProducer& producer, bool bPreprocess)
{
	const ShaderCompileRequest& request = producer.Job.Request;
	const auto& shader = request.Shader.Registration;
	const bool bDxil = IsDxilTarget(request.Target);
	const bool bLibrary = IsRayTracingShaderStage(shader.Stage);
	const auto& output = bPreprocess ? producer.Preprocessed : producer.Code;
	std::vector<std::string>
	    arguments{"-nologo", "-Fo", output.string(), "-T", BuildShaderTargetProfile(request), "-E", std::string(shader.EntryPoint), request.Settings.bEnableOptimizations ? "-O3" : "-Od"};
	if (!bDxil)
	{
		arguments.emplace_back("-spirv");
		arguments.push_back(std::string("-fspv-target-env=vulkan") + GetShaderNativeTarget(request.Target).VulkanEnvironment);
	}

	arguments.insert(arguments.end(), {"-HV", "2021", "-Ges", "-all_resources_bound"});
	if (request.Settings.bTreatWarningsAsErrors)
	{
		arguments.emplace_back("-WX");
	}
	if (bLibrary)
	{
		arguments.emplace_back("-exports");
		arguments.emplace_back(shader.EntryPoint);
		if (bDxil)
		{
			arguments.insert(arguments.end(), {"-auto-binding-space", "0"});
		}
	}
	if (bDxil)
	{
		arguments.emplace_back("-Qstrip_reflect");
		if (request.Settings.bStripDebugInfo)
		{
			arguments.emplace_back("-Qstrip_debug");
		}
		if (!bPreprocess)
		{
			arguments.emplace_back("-Fre");
			arguments.push_back(producer.Reflection.generic_string());
		}
	}
	else
	{
		if constexpr (bSpirVUseDirectXBufferLayout)
		{
			arguments.emplace_back("-fvk-use-dx-layout");
		}
		if constexpr (bSpirVUseUnknownStorageImageFormat)
		{
			arguments.emplace_back("-fspv-use-unknown-image-format");
		}
		if (HasShaderFeature(request.CompilerFeatures, ShaderFeatureFlags::UsesInlineRayQuery))
		{
			arguments.emplace_back("-fspv-extension=SPV_KHR_ray_query");
		}
		const bool bAccelerationStructure = HasShaderFeature(request.CompilerFeatures, ShaderFeatureFlags::UsesAccelerationStructure);
		if (bLibrary || bAccelerationStructure)
		{
			arguments.emplace_back("-fspv-extension=SPV_KHR_ray_tracing");
		}
		if (HasShaderFeature(request.CompilerFeatures, ShaderFeatureFlags::UsesDescriptorIndexing))
		{
			arguments.emplace_back("-fspv-extension=SPV_EXT_descriptor_indexing");
		}
	}
	if (request.Settings.bEnableDebugInfo)
	{
		arguments.emplace_back("-Zi");
		arguments.emplace_back(bDxil ? "-Qsource_in_debug_module" : "-fspv-debug=vulkan-with-source");
		if (bDxil && !bPreprocess)
		{
			arguments.emplace_back("-Fd");
			arguments.push_back(producer.Code.parent_path().generic_string() + "/");
		}
	}
	if (bPreprocess)
	{
		arguments.insert(arguments.end(), {"-P", "-Fi", producer.Preprocessed.generic_string()});
	}
	// Keep the relative source name previously supplied to DXC so embedded debug paths stay stable.
	arguments.push_back(R"(.\.\)" + producer.Input.generic_string());
	return arguments;
}
