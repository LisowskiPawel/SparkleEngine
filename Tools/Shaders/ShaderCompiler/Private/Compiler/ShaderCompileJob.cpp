// The unit of work in a shader cook: what one compile is asked for, what it yields and how it is identified.

#include "Compiler/ShaderCompileJob.h"

#include "Compiler/Dxc/DxcArguments.h"
#include "Compiler/ShaderSourceSnapshot.h"
#include "Core/Public/Hash/FnvHash.h"

#include <algorithm>
#include <format>
#include <iterator>

std::string DescribeShaderCompileJob(const ShaderCompileJob& job)
{
	const ShaderRegistrationDesc& shader = job.Shader.Registration;
	return std::format(
		"shader '{}' source '{}' entry '{}' stage '{}' target '{}'",
		shader.ShaderName,
		shader.SourcePath,
		shader.EntryPoint,
		GetShaderStagePrefix(shader.Stage),
		GetShaderTargetName(job.Target));
}

std::uint64_t HashShaderInputs(const ShaderCompileJob& job, const ShaderCompileResult& result, ShaderSourceSnapshot& sources, std::uint64_t compilerVersion)
{
	std::string identity = std::format("{};", compilerVersion);
	const auto append = [&identity](std::string_view value)
	{
		std::format_to(std::back_inserter(identity), "{}:{};", value.size(), value);
	};

	const std::vector<std::string> dxcArguments = BuildDxcArguments(job);
	std::ranges::for_each(dxcArguments, append);
	if (IsSpirVTarget(job.Target))
	{
		for (const ShaderDescriptorBinding& binding : job.DescriptorBindings)
		{
			append(std::format("{}={}", binding.Name, binding.Binding));
		}
	}
	append(job.Source);
	for (const std::string& path : result.Dependencies)
	{
		append(path);
		append(sources.Read(path));
	}
	return Hash::Fnv1a64(identity);
}
