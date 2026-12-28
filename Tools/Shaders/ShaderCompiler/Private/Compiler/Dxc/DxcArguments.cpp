// The compiler invocation policy: how a job's stage, target and cook options translate into compiler flags.

#include "Compiler/ShaderCompileJob.h"

#include "Cooking/ShaderCookSettings.h"

#include <format>
#include <iterator>

struct DxcTarget final
{
	const char* ShaderModel;
	const char* VulkanEnvironment;
};

static const DxcTarget& GetDxcTarget(ShaderTarget target) noexcept
{
	static constexpr DxcTarget targets[] = {
		{"6_0", nullptr},
		{"6_1", nullptr},
		{"6_2", nullptr},
		{"6_3", nullptr},
		{"6_4", nullptr},
		{"6_5", nullptr},
		{"6_6", nullptr},
		{"6_7", nullptr},
		{"6_6", "vulkan1.1spirv1.4"},
		{"6_6", "vulkan1.2"},
		{"6_6", "vulkan1.3"}};
	static_assert(std::size(targets) == static_cast<std::uint16_t>(ShaderTarget::SpirV16) + 1);

	auto& dxcTarget = targets[static_cast<std::uint16_t>(target)];
	return dxcTarget;
}

static void AppendDxilArguments(const ShaderCookSettings& settings, bool bLibrary, std::vector<std::string>& arguments)
{
	if (bLibrary)
	{
		arguments.insert(arguments.end(), {"-auto-binding-space", "0"});
	}

	arguments.emplace_back("-Qstrip_reflect");
	if (settings.bStripDebugInfo)
	{
		arguments.emplace_back("-Qstrip_debug");
	}
}

static void AppendSpirVArguments(ShaderFeatureFlags features, bool bLibrary, const char* environment, std::vector<std::string>& arguments)
{
	const std::string targetEnvironment = std::format("-fspv-target-env={}", environment);
	arguments.insert(arguments.end(), {"-spirv", targetEnvironment, "-fvk-use-dx-layout", "-fspv-use-unknown-image-format"});

	const bool bUsesInlineRayQuery = HasShaderFeature(features, ShaderFeatureFlags::UsesInlineRayQuery);
	if (bUsesInlineRayQuery)
	{
		arguments.emplace_back("-fspv-extension=SPV_KHR_ray_query");
	}

	const bool bAccelerationStructure = HasShaderFeature(features, ShaderFeatureFlags::UsesAccelerationStructure);
	const bool bUnsupportedResource = bLibrary || bAccelerationStructure;
	if (bUnsupportedResource)
	{
		arguments.emplace_back("-fspv-extension=SPV_KHR_ray_tracing");
	}

	const bool bUsesDescriptorIndexing = HasShaderFeature(features, ShaderFeatureFlags::UsesDescriptorIndexing);
	if (bUsesDescriptorIndexing)
	{
		arguments.emplace_back("-fspv-extension=SPV_EXT_descriptor_indexing");
	}
}

std::vector<std::string> BuildDxcArguments(const ShaderCompileJob& job)
{
	const ShaderRegistrationDesc& shader = job.Shader.Registration;
	const ShaderCookSettings& settings = job.Settings;
	const DxcTarget& target = GetDxcTarget(job.Target);
	const bool bLibrary = IsRayTracingShaderStage(shader.Stage);
	const bool bDxil = IsDxilTarget(job.Target);

	const std::string profile = std::format("{}_{}", bLibrary ? "lib" : GetShaderStagePrefix(shader.Stage), target.ShaderModel);
	const std::string entryPoint(shader.EntryPoint);
	std::vector<std::string> arguments{"-T", profile, "-E", entryPoint, settings.bEnableOptimizations ? "-O3" : "-Od", "-HV", "2021", "-Ges", "-all_resources_bound"};
	if (settings.bTreatWarningsAsErrors)
	{
		arguments.emplace_back("-WX");
	}

	if (bLibrary)
	{
		arguments.insert(arguments.end(), {"-exports", entryPoint});
	}

	if (bDxil)
	{
		AppendDxilArguments(settings, bLibrary, arguments);
	}
	else
	{
		AppendSpirVArguments(shader.Features, bLibrary, target.VulkanEnvironment, arguments);
	}

	if (settings.bEnableDebugInfo)
	{
		arguments.insert(arguments.end(), {"-Zi", bDxil ? "-Qsource_in_debug_module" : "-fspv-debug=vulkan-with-source"});
	}

	return arguments;
}
