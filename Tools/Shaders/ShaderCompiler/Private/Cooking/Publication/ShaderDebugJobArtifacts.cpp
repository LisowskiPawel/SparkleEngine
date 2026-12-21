#include "Cooking/Publication/ShaderDebugArtifactWriter.h"

#include "Compiler/ShaderCompilerToolchain.h"
#include "Compiler/ShaderSourcePreprocessor.h"
#include "Cooking/Planning/ShaderCookPipelinePlan.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>
#include <utility>
#include <nlohmann/json.hpp>

std::filesystem::path ShaderDebugArtifactWriter::WriteInvocation(const std::filesystem::path& argsPath, const ShaderCompileInvocation& invocation)
{
	const auto configurationPath = "sources" / invocation.ConfigurationPath;
	auto outputPath = configurationPath;
	outputPath.replace_extension(".log");
	WriteText(argsPath, nlohmann::json(invocation.Arguments).dump());
	WriteText(configurationPath, invocation.Configuration);
	WriteText(outputPath, invocation.CompilerOutput);
	return outputPath;
}

static nlohmann::json BuildReplayManifest(
	const ShaderCompileJob& job,
	const ShaderDebugArtifactSet& debug,
	const std::string& codeSha256,
	const std::string& compilerInputSha256,
	const std::filesystem::path& outputPath)
{
	const ShaderCompileRequest& request = job.Request;
	const bool bDxil = IsDxilTarget(request.Target);
	const auto compilerInputPath = "sources" / debug.CompilerInputPath;
	auto sources = nlohmann::json::array();
	for (const std::string& path : job.Source.VirtualDependencies)
	{
		const auto sourcePath = "sources" / std::filesystem::path(path).relative_path();
		sources.push_back(sourcePath.generic_string());
	}

	return {
		{"shaderTypeId", Formatting::FormatHexUInt64(request.Shader.Registration.TypeId)},
		{"shaderType", request.Shader.Registration.ShaderName},
		{"sourcePath", request.VirtualSourcePath},
		{"entryPoint", request.Shader.Registration.EntryPoint},
		{"stage", GetShaderStagePrefix(request.Shader.Registration.Stage)},
		{"target", GetShaderTargetName(request.Target)},
		{"backend", kShaderCompilerName},
		{"backendVersion", job.BackendVersion},
		{"format", bDxil ? "Dxil" : "SpirV"},
		{"sourceHash", Formatting::FormatHexUInt64(job.Source.ContentHash)},
		{"includeClosureHash", Formatting::FormatHexUInt64(job.Source.DependencyClosureHash)},
		{"requestHash", Formatting::FormatHexUInt64(job.RequestHash)},
		{"compileInputHash", Formatting::FormatHexUInt64(job.InputHash)},
		{"codeSha256", codeSha256},
		{"compilerInputSha256", compilerInputSha256},
		{"compilerInputPath", compilerInputPath.generic_string()},
		{"configurationPath", ("sources" / debug.Invocation->ConfigurationPath).generic_string()},
		{"compilerOutputPath", outputPath.generic_string()},
		{"executionWorkingDirectory", Strings::ToNarrow(debug.Invocation->WorkingDirectory.generic_wstring())},
		{"replayWorkingDirectory", "sources"},
		{"replayCompilerOverrideRequired", true},
		{"optimized", request.Settings.bEnableOptimizations},
		{"symbolName", debug.SymbolName},
		{"compilerLookupKeyKind", nullptr},
		{"debugInformation", bDxil ? "full-pdb" : "embedded-spirv"},
		{"sourceMapping", "unqualified"},
		{"sources", std::move(sources)}
	};
}

std::string ShaderDebugArtifactWriter::WriteJob(const ShaderCompileJob& job, const ShaderCompileResult& result)
{
	const ShaderCompileRequest& request = job.Request;
	const auto& debug = result.DebugArtifacts;
	const bool bDxil = IsDxilTarget(request.Target);
	const auto target = GetShaderTargetName(request.Target);
	const auto shaderType = Formatting::FormatHexUInt64(request.Shader.Registration.TypeId);
	const std::filesystem::path bundle = std::format("{}-{}", shaderType, target);

	const auto codeSha256 = WriteBytes(bundle / (bDxil ? "shader.dxil" : "shader.spv"), std::as_bytes(std::span(result.Bytecode)));

	const auto compilerInputPath = "sources" / debug.CompilerInputPath;
	const auto compilerInputSha256 = WriteText(compilerInputPath, job.Source.Text);
	const std::string_view preprocessed = debug.PreprocessedSource.empty() ? job.Source.Text : debug.PreprocessedSource;
	WriteText(bundle / "preprocessed-source.hlsl", preprocessed);
	if (!debug.Disassembly.empty())
	{
		WriteText(bundle / "disassembly.txt", debug.Disassembly);
	}
	const auto outputPath = WriteInvocation(bundle / "compile-args.json", *debug.Invocation);
	if (debug.PreprocessingInvocation)
	{
		WriteInvocation(bundle / "preprocess-args.json", *debug.PreprocessingInvocation);
	}
	if (bDxil)
	{
		WriteBytes(bundle / debug.SymbolName, std::as_bytes(std::span(debug.Symbols)));
	}

	const auto document = BuildReplayManifest(job, debug, codeSha256, compilerInputSha256, outputPath);
	const auto requestPath = bundle / "compile-request.json";
	WriteText(requestPath, document.dump());
	return requestPath.generic_string();
}
