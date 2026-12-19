#include "PCH.h"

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
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <thread>
#include <tuple>
#include <utility>

class ShaderMakeStaging final
{
public:
	ShaderMakeStaging();
	~ShaderMakeStaging();
	ShaderMakeStaging(const ShaderMakeStaging&) = delete;
	ShaderMakeStaging& operator=(const ShaderMakeStaging&) = delete;

	std::filesystem::path Directory;
	bool bCanRemove = true;
};

ShaderMakeStaging::ShaderMakeStaging()
{
	const std::filesystem::path parent = SparkleTools::ResolveToolOutputPaths(Filesystem::GetWorkspaceRootPath()).ArtifactRoot / ".shader-make";
	std::filesystem::create_directories(parent);
	const DWORD attributes = GetFileAttributesW(parent.c_str());
	if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
	{
		throw Diagnostics::Error("ShaderMake staging requires an owned directory without a reparse point.");
	}
	const auto clock = std::chrono::steady_clock::now().time_since_epoch().count();
	Directory = parent / std::format("{:x}-{:x}", GetCurrentProcessId(), clock);
	if (!std::filesystem::create_directory(Directory))
	{
		throw Diagnostics::Error("ShaderMake requires a fresh invocation directory.");
	}
}

ShaderMakeStaging::~ShaderMakeStaging()
{
	if (!bCanRemove)
	{
		return;
	}
	try
	{
		const DWORD rootAttributes = GetFileAttributesW(Directory.c_str());
		if (rootAttributes == INVALID_FILE_ATTRIBUTES || (rootAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
		{
			return;
		}
		for (const auto& entry : std::filesystem::recursive_directory_iterator(Directory))
		{
			const DWORD attributes = GetFileAttributesW(entry.path().c_str());
			if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
			{
				return;
			}
		}
		std::error_code ignored;
		std::filesystem::remove_all(Directory, ignored);
	}
	catch (...)
	{
		// Preserve inaccessible staging rather than masking the compilation result.
	}
}

struct ShaderMakeGroup final
{
	ShaderTarget Target = kDefaultShaderTarget;
	bool bEnableDebugInfo = false;
	std::vector<ShaderMakeProducer> Producers;
};

static ShaderMakeProducer MakeProducer(const ShaderCompileJob& job, std::size_t index)
{
	const std::string name = std::format("p{:x}", index);
	const std::string suffix = job.Request.EntryPoint == "main" ? "" : "_" + job.Request.EntryPoint;
	const std::filesystem::path output = std::filesystem::path("out") / name;
	const char* extension = IsDxilTarget(job.Request.Target) ? ".dxil" : ".spirv";
	return {
	    .Job = job,
	    .ResultIndex = index,
	    .Name = name,
	    .Input = std::filesystem::path("_generated") / (name + ".hlsl"),
	    .Code = output / (name + suffix + extension),
	    .Reflection = output / "reflection.bin",
	    .Preprocessed = std::filesystem::path("preprocessed") / name / (name + suffix + ".hlsl")};
}

static std::vector<ShaderMakeGroup> GroupProducers(std::span<const ShaderCompileJob> jobs, std::span<const std::size_t> indices)
{
	std::vector<ShaderMakeGroup> groups;
	for (std::size_t index = 0; index < indices.size(); ++index)
	{
		const ShaderCompileJob& job = jobs[indices[index]];
		const auto key = std::tie(job.Request.Target, job.Request.bEnableDebugInfo);
		const auto group = std::ranges::find_if(groups, [&key](const ShaderMakeGroup& candidate) { return std::tie(candidate.Target, candidate.bEnableDebugInfo) == key; });
		if (group == groups.end())
		{
			groups.push_back({.Target = job.Request.Target, .bEnableDebugInfo = job.Request.bEnableDebugInfo});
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
		WriteCompilerText(root / producer.Input, producer.Job.Request.SourceCode);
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
    ShaderMakeStaging& staging,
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
	WriteCompilerText(staging.Directory / invocation->ConfigurationPath, invocation->Configuration);
	Process::ChildProcessRequest process;
	process.ExecutablePath = Filesystem::GetExecutableDirectory() / "ShaderMake.exe";
	const std::filesystem::path compiler = Filesystem::GetExecutableDirectory() / "dxc.exe";
	const std::string compilerPath = Strings::ToNarrow(compiler.lexically_relative(staging.Directory).generic_wstring());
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
	process.WorkingDirectory = staging.Directory;
	invocation->Arguments.push_back(Strings::ToNarrow(process.ExecutablePath.generic_wstring()));
	invocation->Arguments.insert(invocation->Arguments.end(), process.Arguments.begin(), process.Arguments.end());
	staging.bCanRemove = false;
	Process::ChildProcessResult result = Process::RunChildProcess(process);
	staging.bCanRemove = !result.bLaunched || result.FailureReason.empty();
	if (!result.Succeeded())
	{
		const char* action = operation == ShaderMakeOperation::Compile ? "compile" : "preprocess";
		std::string failure = std::format("ShaderMake {} {} batch failed (exit {}).", kShaderCompilerName, action, result.ExitCode);
		if (!result.FailureReason.empty())
		{
			failure += " " + result.FailureReason;
		}
		if (!staging.bCanRemove)
		{
			failure += "\nRetained invocation: " + Strings::ToNarrow(staging.Directory.native());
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
		ShaderMakeStaging staging;
		WriteCompilerInputs(staging.Directory, group, sources);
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
				results[producer.ResultIndex] = ReadShaderMakeOutput(staging.Directory, producer, invocation, preprocessing);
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
				ToolConsole::Progress(std::format("Shader variants compiled {}/{} | {} ({})", compiled, total, request.ShaderTypeName, filename));
			}
		}
	}
	return results;
}
