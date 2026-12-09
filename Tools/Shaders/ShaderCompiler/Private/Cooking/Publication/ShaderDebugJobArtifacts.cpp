#include "PCH.h"

#include "Cooking/Publication/ShaderDebugArtifactWriter.h"

#include "Compiler/ShaderCompilerToolchain.h"
#include "Cooking/Planning/ShaderCookPipelinePlan.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Paths/PathUtils.h"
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

std::string ShaderDebugArtifactWriter::WriteJob(const ShaderCompileJob& job, const ShaderCompileResult& result)
{
	const ShaderCompileRequest& request = job.Request;
	const auto& debug = result.DebugArtifacts;
	const bool bDxil = IsDxilTarget(request.Target);
	const auto target = GetShaderTargetName(request.Target);
	const auto shaderType = Formatting::FormatHexUInt64(request.ShaderType);
	const auto inputHash = Formatting::FormatHexUInt64(job.InputHash);
	const std::filesystem::path bundle = std::format(
	    "{}__{}__{}__{}__{}",
	    Paths::MakeSafePathComponent(request.ShaderTypeName),
	    shaderType,
	    Paths::MakeSafePathComponent(kShaderCompilerName),
	    Paths::MakeSafePathComponent(target),
	    inputHash);

	const auto codeSha256 = WriteBytes(bundle / (bDxil ? "shader.dxil" : "shader.spv"), std::as_bytes(std::span(result.Bytecode)));
	auto sources = nlohmann::json::array();
	for (const ShaderSourceFile& source : request.SourceFiles)
	{
		const auto sourcePath = "sources" / std::filesystem::path(source.VirtualPath).relative_path();
		[[maybe_unused]] const auto sourceSha256 = WriteText(sourcePath, source.Contents);
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		VerifyCapturedSource(request, source.VirtualPath, sourceSha256);
#endif
		sources.push_back(sourcePath.generic_string());
	}

	const auto compilerInputPath = "sources" / debug.CompilerInputPath;
	const auto compilerInputSha256 = WriteText(compilerInputPath, request.SourceCode);
	const std::string_view preprocessed = debug.PreprocessedSource.empty() ? request.SourceCode : debug.PreprocessedSource;
	WriteText(bundle / "preprocessed-source.hlsl", preprocessed);
	WriteText(bundle / "reflection.json", BuildReflectionJson(result.Reflection));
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

	const nlohmann::json document{
	    {"shaderTypeId", shaderType},
	    {"shaderType", request.ShaderTypeName},
	    {"sourcePath", request.VirtualSourcePath},
	    {"entryPoint", request.EntryPoint},
	    {"stage", GetShaderStagePrefix(request.Stage)},
	    {"target", target},
	    {"backend", kShaderCompilerName},
	    {"backendVersion", job.BackendVersion},
	    {"format", bDxil ? "Dxil" : "SpirV"},
	    {"sourceHash", Formatting::FormatHexUInt64(job.SourceContentHash)},
	    {"includeClosureHash", Formatting::FormatHexUInt64(job.DependencyClosureHash)},
	    {"requestHash", Formatting::FormatHexUInt64(job.RequestHash)},
	    {"compileInputHash", inputHash},
	    {"codeSha256", codeSha256},
	    {"compilerInputSha256", compilerInputSha256},
	    {"compilerInputPath", compilerInputPath.generic_string()},
	    {"configurationPath", ("sources" / debug.Invocation->ConfigurationPath).generic_string()},
	    {"compilerOutputPath", outputPath.generic_string()},
	    {"executionWorkingDirectory", Strings::ToNarrow(debug.Invocation->WorkingDirectory.generic_wstring())},
	    {"replayWorkingDirectory", "sources"},
	    {"replayCompilerOverrideRequired", true},
	    {"optimized", request.bEnableOptimizations},
	    {"symbolName", debug.SymbolName},
	    {"compilerLookupKeyKind", nullptr},
	    {"debugInformation", bDxil ? "full-pdb" : "embedded-spirv"},
	    {"sourceMapping", "unqualified"},
	    {"sources", std::move(sources)}};
	const auto requestPath = bundle / "compile-request.json";
	WriteText(requestPath, document.dump());
	WriteText(bundle / "defines.json", nlohmann::json(request.Defines).dump());
	return requestPath.generic_string();
}

std::string ShaderDebugArtifactWriter::BuildReflectionJson(const ShaderReflection& reflection)
{
	nlohmann::json document{
	    {"threadGroupSize", reflection.ThreadGroupSize},
	    {"entryFlags", reflection.EntryFlags},
	    {"waveSize", reflection.WaveSize},
	    {"bindings", nlohmann::json::array()},
	    {"constantBuffers", nlohmann::json::array()},
	    {"inputElements", nlohmann::json::array()},
	    {"pushConstants", nlohmann::json::array()},
	    {"specializationConstants", nlohmann::json::array()}};

	for (const ShaderReflectionResourceBinding& binding : reflection.Bindings)
	{
		document["bindings"].push_back(
		    {{"name", binding.Name},
		        {"set", binding.Set},
		        {"slot", binding.Slot},
		        {"arrayCount", binding.ArrayCount},
		        {"sizeInBytes", binding.SizeInBytes},
		        {"readOnly", binding.bIsReadOnly},
		        {"constantBufferIndex", binding.ConstantBufferIndex}});
	}
	for (const ShaderReflectionConstantBuffer& buffer : reflection.ConstantBuffers)
	{
		document["constantBuffers"].push_back({{"name", buffer.Name}, {"sizeInBytes", buffer.SizeInBytes}, {"memberCount", buffer.Members.size()}});
	}
	for (const ShaderReflectionInputElement& input : reflection.InputElements)
	{
		document["inputElements"].push_back({{"semantic", input.Semantic}, {"semanticIndex", input.SemanticIndex}, {"location", input.Location}, {"componentCount", input.ComponentCount}});
	}
	for (const ShaderReflectionPushConstantRange& range : reflection.PushConstants)
	{
		document["pushConstants"].push_back({{"offsetInBytes", range.OffsetInBytes}, {"sizeInBytes", range.SizeInBytes}, {"visibilityMask", static_cast<unsigned>(range.VisibilityMask)}});
	}
	for (const ShaderReflectionSpecializationConstant& constant : reflection.SpecializationConstants)
	{
		document["specializationConstants"].push_back({{"name", constant.Name}, {"constantId", constant.ConstantId}, {"defaultValueBits", constant.DefaultValueBits}});
	}
	return document.dump();
}
