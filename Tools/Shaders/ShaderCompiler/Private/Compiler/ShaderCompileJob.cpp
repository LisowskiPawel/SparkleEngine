// The unit of work in a shader cook: what one compile is asked for, what it yields and how it is identified.

#include "Compiler/ShaderCompileJob.h"

#include "Compiler/ShaderSourceSnapshot.h"
#include "Core/Public/Hash/FnvHash.h"

#include <algorithm>
#include <format>
#include <iterator>

std::string DescribeShaderCompileJob(const ShaderCompileJob& job)
{
	const ShaderRegistrationDesc& shader = job.Shader.Registration;
	const auto shaderStagePrefix = GetShaderStagePrefix(shader.Stage);
	const auto shaderTargetName = GetShaderTargetName(job.Target);
	auto describeShaderCompileJob = std::format(
		"shader '{}' source '{}' entry '{}' stage '{}' target '{}'",
		shader.ShaderName,
		shader.SourcePath,
		shader.EntryPoint,
		shaderStagePrefix,
		shaderTargetName);
	return describeShaderCompileJob;
}

std::uint64_t HashShaderInputs(const ShaderCompileJob& job, const ShaderCompileResult& result, ShaderSourceSnapshot& sources, std::uint64_t compilerVersion)
{
	std::string identity = std::format("{};", compilerVersion);
	const auto append = [&identity](std::string_view value)
	{
		const auto valueSize = value.size();
		std::format_to(std::back_inserter(identity), "{}:{};", valueSize, value);
	};

	const std::vector<std::string> dxcArguments = BuildDxcArguments(job);
	std::ranges::for_each(dxcArguments, append);

	const bool bIsSpirVTarget = IsSpirVTarget(job.Target);
	if (bIsSpirVTarget)
	{
		for (const ShaderDescriptorBinding& binding : job.DescriptorBindings)
		{
			const std::string text = std::format("{}={}", binding.Name, binding.Binding);
			append(text);
		}
	}

	append(job.Source);
	for (const std::string& path : result.Dependencies)
	{
		append(path);
		auto contents = sources.Read(path);
		append(std::move(contents));
	}

	const std::uint64_t hashShaderInputs = Hash::Fnv1a64(identity);
	return hashShaderInputs;
}
