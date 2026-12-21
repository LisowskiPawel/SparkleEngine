#include "Cooking/Compilation/ShaderMake/ShaderMakeBatch.h"
#include "Cooking/Compilation/ShaderMake/ShaderMakeConfig.h"
#include "Cooking/Compilation/ShaderMake/ShaderMakeOutputs.h"
#include "Cooking/Compilation/ShaderMake/ShaderMakeProducer.h"
#include "Cooking/ShaderCookDiagnostics.h"
#include "Cooking/ShaderCookSettings.h"
#include "Compiler/ShaderCompilerToolchain.h"
#include "Compiler/ShaderSourcePreprocessor.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "ToolOutputPaths.h"
#include "ToolConsole.h"
#include "ScratchDirectory.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <thread>
#include <tuple>
#include <utility>

struct ShaderMakeGroup final
{
	ShaderTarget Target = kDefaultShaderTarget;
	bool bEnableDebugInfo = false;
	std::vector<ShaderMakeProducer> Producers;
};

static ShaderMakeProducer MakeProducer(const ShaderCompileJob& job, std::size_t index)
{
	const std::string name = std::format("p{:x}", index);
	const auto entryPoint = job.Request.Shader.Registration.EntryPoint;
	const std::string suffix = entryPoint == "main" ? "" : std::format("_{}", entryPoint);
	const std::filesystem::path output = std::filesystem::path("out") / name;
	const char* extension = IsDxilTarget(job.Request.Target) ? ".dxil" : ".spirv";
	return {
		.Job = job,
		.ResultIndex = index,
		.Name = name,
		.Input = std::filesystem::path("_generated") / (name + ".hlsl"),
		.Code = output / (name + suffix + extension),
		.Reflection = output / "reflection.bin",
		.Preprocessed = std::filesystem::path("preprocessed") / name / (name + suffix + ".hlsl")
	};
}

static std::vector<ShaderMakeGroup> GroupProducers(std::span<const ShaderCompileJob> jobs, std::span<const std::size_t> indices)
{
	std::vector<ShaderMakeGroup> groups;
	for (std::size_t index = 0; index < indices.size(); ++index)
	{
		const ShaderCompileJob& job = jobs[indices[index]];
		const auto key = std::tie(job.Request.Target, job.Request.Settings.bEnableDebugInfo);
		const auto group = std::ranges::find_if(groups, [&key](const ShaderMakeGroup& candidate) { return std::tie(candidate.Target, candidate.bEnableDebugInfo) == key; });
		if (group == groups.end())
		{
			groups.push_back({.Target = job.Request.Target, .bEnableDebugInfo = job.Request.Settings.bEnableDebugInfo});
			groups.back().Producers.push_back(MakeProducer(job, index));
		}
		else
		{
			group->Producers.push_back(MakeProducer(job, index));
		}
	}
	return groups;
}

static void WriteCompilerText(const std::filesystem::path& path, std::string_view text)
{
	std::string error;
	if (!Files::TryWriteAllText(path, text, error))
	{
		throw Diagnostics::Error(error);
	}
}

static void WriteCompilerInputs(const std::filesystem::path& root, const ShaderMakeGroup& group, const ShaderSourceSnapshot& snapshot)
{
	for (const ShaderMakeProducer& producer : group.Producers)
	{
		WriteCompilerText(root / producer.Input, producer.Job.Source.Text);
	}
	if (group.bEnableDebugInfo)
	{
		for (const auto& [path, contents] : snapshot.GetFiles())
		{
			WriteCompilerText(root / std::filesystem::path(path).relative_path(), contents);
		}
	}
}

static void VerifyToolchain(std::uint64_t expected)
{
	if (ReadShaderCompilerToolchain().Version != expected)
	{
		throw Diagnostics::Error("Shader compiler inputs changed after planning.");
	}
}

static std::shared_ptr<const ShaderCompileInvocation> RunShaderMake(
	SparkleTools::ScratchDirectory& staging,
	const ShaderMakeGroup& group,
	std::size_t groupIndex,
	std::uint32_t workers,
	ShaderMakeOperation operation)
{
	const ShaderCompileJob& job = group.Producers.front().Job;
	VerifyToolchain(job.BackendVersion);
	auto invocation = std::make_shared<ShaderCompileInvocation>();
	invocation->ConfigurationPath = std::filesystem::path("_requests") / std::format("group-{}{}.cfg", groupIndex, operation == ShaderMakeOperation::Preprocess ? "-preprocess" : "");
	invocation->Configuration = BuildShaderMakeConfiguration(group.Producers, operation);
	WriteCompilerText(staging.GetPath() / invocation->ConfigurationPath, invocation->Configuration);
	Process::ChildProcessRequest process;
	process.ExecutablePath = Filesystem::GetExecutableDirectory() / "ShaderMake.exe";
	const std::filesystem::path compiler = Filesystem::GetExecutableDirectory() / "dxc.exe";
	const std::string compilerPath = Strings::ToNarrow(compiler.lexically_relative(staging.GetPath()).generic_wstring());
	const bool bShellSafe = !compilerPath.empty()
		&& std::ranges::all_of(
			compilerPath,
			[](unsigned char character)
			{
				return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') || (character >= '0' && character <= '9') || character == '/' || character == '.'
					|| character == '_' || character == '-';
			});
	if (!bShellSafe)
	{
		throw Diagnostics::Error("ShaderMake requires a same-volume compiler path with ASCII artifact components.");
	}
	process.Arguments = BuildShaderMakeArguments(job, invocation->ConfigurationPath.generic_string(), compilerPath, workers, operation);
	process.WorkingDirectory = staging.GetPath();
	invocation->Arguments.push_back(Strings::ToNarrow(process.ExecutablePath.generic_wstring()));
	invocation->Arguments.insert(invocation->Arguments.end(), process.Arguments.begin(), process.Arguments.end());
	staging.Settle(false);
	Process::ChildProcessResult result = Process::RunChildProcess(process);
	staging.Settle(result.bTreeSettled);
	if (!result.Succeeded())
	{
		const char* action = operation == ShaderMakeOperation::Compile ? "compile" : "preprocess";
		std::string failure = std::format("ShaderMake {} {} batch failed (exit {}).", kShaderCompilerName, action, result.ExitCode);
		if (!result.FailureReason.empty())
		{
			failure += " " + result.FailureReason;
		}
		if (!result.bTreeSettled)
		{
			failure += "\nRetained invocation: " + Strings::ToNarrow(staging.GetPath().native());
		}
		throw Diagnostics::Error(failure + "\n" + result.CapturedOutput);
	}
	invocation->WorkingDirectory = process.WorkingDirectory;
	invocation->CompilerOutput = std::move(result.CapturedOutput);
	VerifyToolchain(job.BackendVersion);
	return invocation;
}

std::vector<ShaderCompileResult> CompileShaderMakeProducers(
	const ShaderCookSettings& settings,
	std::span<const ShaderCompileJob> jobs,
	std::span<const std::size_t> producerIndices,
	const ShaderSourceSnapshot& sources)
{
	const std::uint32_t hardwareThreads = std::max(1u, std::thread::hardware_concurrency());
	const std::uint32_t workers = std::clamp(settings.maximumParallelCompiles, 1u, std::min(hardwareThreads, 8u));
	const std::vector<ShaderMakeGroup> groups = GroupProducers(jobs, producerIndices);
	const auto total = producerIndices.size();
	std::vector<ShaderCompileResult> results(total);
	const auto reportEvery = (total + 9) / 10;
	std::size_t compiled = 0;
	for (std::size_t index = 0; index < groups.size(); ++index)
	{
		const ShaderMakeGroup& group = groups[index];
		const auto groupSize = group.Producers.size();
		ToolConsole::Progress(std::format("Shader variants compiled {}/{} | compiling {} for {}", compiled, total, groupSize, GetShaderTargetName(group.Target)));
		const auto artifacts = SparkleTools::ResolveToolOutputPaths(Filesystem::GetWorkspaceRootPath()).ArtifactRoot;
		SparkleTools::ScratchDirectory staging(artifacts / ".shader-make");
		WriteCompilerInputs(staging.GetPath(), group, sources);
		const auto invocation = RunShaderMake(staging, group, index, workers, ShaderMakeOperation::Compile);
		std::shared_ptr<const ShaderCompileInvocation> preprocessing;
		if (group.bEnableDebugInfo)
		{
			preprocessing = RunShaderMake(staging, group, index, workers, ShaderMakeOperation::Preprocess);
		}
		for (const ShaderMakeProducer& producer : group.Producers)
		{
			try
			{
				results[producer.ResultIndex] = ReadShaderMakeOutput(staging.GetPath(), producer, invocation, preprocessing);
			}
			catch (const std::exception& error)
			{
				throw Diagnostics::Error(std::format("Failed to ingest {} - {}", FormatShaderCompileJob(producer.Job), error.what()));
			}
			++compiled;
			if (compiled % reportEvery == 0 || compiled == total)
			{
				const auto& request = producer.Job.Request;
				const std::string_view source = request.VirtualSourcePath;
				const auto filename = source.substr(source.find_last_of('/') + 1);
				ToolConsole::Progress(std::format("Shader variants compiled {}/{} | {} ({})", compiled, total, request.Shader.Registration.ShaderName, filename));
			}
		}
	}
	return results;
}
