#include "Cooking/Publication/ShaderDebugArtifactWriter.h"

#include "Assets/Public/Publication/FileSetPublication.h"
#include "Compiler/ShaderSourceSnapshot.h"
#include "Cooking/Compilation/Dxc/DxcArguments.h"
#include "Cooking/Planning/ShaderCookPlan.h"
#include "Cooking/Publication/ShaderSourceReceipt.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Hash/Sha256Hash.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <format>

ShaderDebugArtifactWriter::ShaderDebugArtifactWriter(const std::filesystem::path& rootDirectory) :
	m_directory(std::filesystem::absolute(rootDirectory) / std::format("cook-{}", std::chrono::steady_clock::now().time_since_epoch().count()))
{
	std::filesystem::create_directories(rootDirectory);
	if (!std::filesystem::create_directory(m_directory))
	{
		throw Diagnostics::Error("Shader debug export requires a fresh output directory.");
	}
}

std::string ShaderDebugArtifactWriter::Write(const std::filesystem::path& relativePath, std::span<const std::byte> contents)
{
	Files::WriteFileBytes(m_directory / relativePath, contents);
	return m_fileHashes[relativePath.generic_string()] = Hash::Sha256Hex(contents);
}

std::string ShaderDebugArtifactWriter::Write(const std::filesystem::path& relativePath, std::string_view contents)
{
	return Write(relativePath, std::as_bytes(std::span(contents)));
}

std::string ShaderDebugArtifactWriter::WriteJob(const ShaderCompileJob& job, const ShaderCompileResult& result)
{
	const auto& shader = job.Shader.Registration;
	const bool bDxil = IsDxilTarget(job.Target);
	const std::filesystem::path bundle = std::format("{}-{}", shader.ShaderName, GetShaderTargetName(job.Target));
	const auto compilerInput = bundle / "compiler-input.hlsl";
	auto replay = BuildDxcArguments(job);
	replay.insert(replay.begin(), "dxc.exe");
	// Run from the bundle, the exported sources stand in for the virtual root.
	replay.insert(replay.end(), {"-I", "../sources", compilerInput.filename().string()});

	const nlohmann::json request{
		{"shaderType", shader.ShaderName},
		{"shaderTypeId", Formatting::FormatHexUInt64(shader.TypeId)},
		{"sourcePath", shader.SourcePath},
		{"entryPoint", shader.EntryPoint},
		{"stage", GetShaderStagePrefix(shader.Stage)},
		{"target", GetShaderTargetName(job.Target)},
		{"compileInputHash", Formatting::FormatHexUInt64(result.InputHash)},
		{"codeSha256", Write(bundle / (bDxil ? "shader.dxil" : "shader.spv"), std::as_bytes(std::span(result.Bytecode)))},
		{"compilerInputPath", compilerInput.generic_string()},
		{"compilerInputSha256", Write(compilerInput, job.Source)},
		{"compilerOutput", result.CompilerOutput},
		{"replayArguments", replay},
		{"optimized", job.Settings.bEnableOptimizations},
		{"debugInformation", bDxil ? "full-pdb" : "embedded-spirv"},
		{"symbolName", result.SymbolName},
		{"sources", result.Dependencies}
	};
	Write(bundle / "disassembly.txt", result.Disassembly);
	if (bDxil)
	{
		Write(bundle / result.SymbolName, std::as_bytes(std::span(result.Symbols)));
	}
	const auto requestPath = bundle / "compile-request.json";
	Write(requestPath, request.dump());
	return requestPath.generic_string();
}

std::filesystem::path ShaderDebugArtifactWriter::StageManifest(
	const ShaderCookPlan& plan,
	std::span<const ShaderCompileResult> results,
	const ShaderSourceSnapshot& snapshot,
	const std::filesystem::path& mapPath,
	const std::filesystem::path& libraryPath,
	Files::FileSetPublisher& publisher)
{
	const auto& executable = plan.toolchain.Files.front();
	const auto& sources = snapshot.GetFiles();
	if (const auto receipt = ReadShaderSourceReceipt(executable.Sha256, sources))
	{
		Write("product-receipt.json", *receipt);
	}
	for (const auto& [path, contents] : sources)
	{
		Write("sources" / std::filesystem::path(path).relative_path(), contents);
	}

	auto modules = nlohmann::json::object();
	for (const auto& module : plan.toolchain.Files)
	{
		modules[module.Name] = module.Sha256;
	}
	auto jobs = nlohmann::json::array();
	for (std::size_t index = 0; index < results.size(); ++index)
	{
		jobs.push_back(WriteJob(plan.jobs[index], results[index]));
	}

	const nlohmann::json document{
		{"scope", plan.bFullCatalog ? "registered-catalog" : "compiled-selection"},
		{"globalShaderMapSha256", Hash::Sha256Hex(mapPath)},
		{"cookedShaderLibrarySha256", Hash::Sha256Hex(libraryPath)},
		{"shaderCompilerExecutableSha256", executable.Sha256},
		{"compilerModules", modules},
		{"jobs", jobs},
		{"files", m_fileHashes}
	};
	const auto manifest = publisher.StageFile(m_directory / "shader-export.json");
	const std::string text = document.dump();
	Files::WriteFileBytes(manifest.StagedPath, std::as_bytes(std::span(text)));
	return manifest.PublishedPath;
}
