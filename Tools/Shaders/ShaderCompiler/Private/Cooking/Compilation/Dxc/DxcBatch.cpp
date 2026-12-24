#include "Cooking/Compilation/Dxc/DxcBatch.h"

#include "Compiler/ShaderCompilerToolchain.h"
#include "Compiler/ShaderSourcePreprocessor.h"
#include "Cooking/Compilation/Dxc/DxcArguments.h"
#include "Cooking/Compilation/Dxc/DxcOutput.h"
#include "Cooking/Compilation/Dxc/DxcProducer.h"
#include "Cooking/ShaderCookDiagnostics.h"
#include "Cooking/ShaderCookSettings.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "CookTaskRange.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ScratchDirectory.h"
#include "ToolOutputPaths.h"

#include <algorithm>
#include <atomic>
#include <format>
#include <utility>

static DxcProducer MakeProducer(const ShaderCompileJob& job)
{
	const auto target = static_cast<std::uint16_t>(job.Request.Target);
	const auto shaderType = job.Request.Shader.Registration.TypeId;
	const std::string name = std::format("p{:x}-{:x}", shaderType, target);
	const auto entryPoint = job.Request.Shader.Registration.EntryPoint;
	const std::string suffix = entryPoint == "main" ? "" : std::format("_{}", entryPoint);
	const std::filesystem::path output = std::filesystem::path("out") / name;
	const char* extension = IsDxilTarget(job.Request.Target) ? ".dxil" : ".spirv";
	return {.Job = job, .Input = std::filesystem::path("_generated") / (name + ".hlsl"), .Code = output / (name + suffix + extension), .Reflection = output / "reflection.bin"};
}

static void WriteCompilerText(const std::filesystem::path& path, std::string_view text)
{
	std::string error;
	if (!Files::TryWriteAllText(path, text, error))
	{
		throw Diagnostics::Error(error);
	}
}

static void VerifyToolchain(std::uint64_t expected)
{
	if (ReadShaderCompilerToolchain().Version != expected)
	{
		throw Diagnostics::Error("Shader compiler inputs changed after planning.");
	}
}

static ShaderCompileInvocation RunDxc(const std::filesystem::path& root, const DxcProducer& producer, std::atomic<bool>& bUnsettled)
{
	Process::ChildProcessRequest process;
	process.ExecutablePath = Filesystem::GetExecutableDirectory() / "dxc.exe";
	process.Arguments = BuildDxcArguments(producer);
	process.WorkingDirectory = root;
	auto outputDirectory = producer.Code.parent_path();
	std::filesystem::create_directories(root / outputDirectory);
	auto result = Process::RunChildProcess(process);
	if (!result.bTreeSettled)
	{
		bUnsettled.store(true, std::memory_order_relaxed);
	}
	if (!result.Succeeded())
	{
		const auto& job = producer.Job;
		auto message = std::format("DXC compile failed for {} (exit {}). {}\n{}", FormatShaderCompileJob(job), result.ExitCode, result.FailureReason, result.CapturedOutput);
		if (!result.bTreeSettled)
		{
			message += "\nRetained invocation: " + Strings::ToNarrow(root.native());
		}
		throw Diagnostics::Error(message);
	}
	if (!producer.Job.Request.Settings.bEnableDebugInfo)
	{
		return {};
	}
	process.Arguments.insert(process.Arguments.begin(), Strings::ToNarrow(process.ExecutablePath.generic_wstring()));
	return {.Arguments = std::move(process.Arguments), .WorkingDirectory = root, .OutputDirectory = std::move(outputDirectory), .CompilerOutput = std::move(result.CapturedOutput)};
}

static ShaderCompileResult CompileProducer(const std::filesystem::path& root, const DxcProducer& producer, std::atomic<bool>& bUnsettled)
{
	WriteCompilerText(root / producer.Input, producer.Job.Source.Text);
	auto invocation = RunDxc(root, producer, bUnsettled);
	return ReadDxcOutput(root, producer, std::move(invocation));
}

std::vector<ShaderCompileResult> CompileDxcProducers(std::span<const ShaderCompileJob> jobs, std::span<const std::size_t> producerIndices, const ShaderSourceSnapshot& sources)
{
	if (producerIndices.empty())
	{
		return {};
	}
	const auto& first = jobs[producerIndices.front()];
	const auto& settings = first.Request.Settings;
	const auto artifacts = SparkleTools::ResolveToolOutputPaths(Filesystem::GetWorkspaceRootPath()).ArtifactRoot;
	SparkleTools::ScratchDirectory staging(artifacts / ".dxc");
	if (settings.bEnableDebugInfo)
	{
		for (const auto& [path, contents] : sources.GetFiles())
		{
			WriteCompilerText(staging.GetPath() / std::filesystem::path(path).relative_path(), contents);
		}
	}
	VerifyToolchain(first.BackendVersion);
	std::vector<ShaderCompileResult> results(producerIndices.size());
	std::atomic<bool> bUnsettled = false;
	const auto prepare = [&](std::size_t index)
	{
		const auto producer = MakeProducer(jobs[producerIndices[index]]);
		results[index] = CompileProducer(staging.GetPath(), producer, bUnsettled);
	};
	const auto source = [&](std::size_t index) -> std::filesystem::path
	{
		return jobs[producerIndices[index]].Request.VirtualSourcePath;
	};
	staging.Settle(false);
	try
	{
		const auto maximumWorkers = std::clamp(settings.maximumParallelCompiles, 1u, 8u);
		Cooking::RunCookRange("Shader variants compiled", producerIndices.size(), prepare, source, maximumWorkers);
	}
	catch (...)
	{
		staging.Settle(!bUnsettled.load(std::memory_order_relaxed));
		throw;
	}
	staging.Settle(!bUnsettled.load(std::memory_order_relaxed));
	VerifyToolchain(first.BackendVersion);
	return results;
}
