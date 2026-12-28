// Exports the evidence behind one cook for shader debugging: exact code, symbols, sources and compiler inputs.

#include "Cooking/Artifacts/ShaderDebugArtifactWriter.h"

#include "Compiler/ShaderSourceSnapshot.h"
#include "Cooking/Planning/ShaderCookPlan.h"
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
	const bool bCreateDirectory = std::filesystem::create_directory(m_directory);
	if (!bCreateDirectory)
	{
		throw Diagnostics::Error("Shader debug export requires a fresh output directory.");
	}
}

std::string ShaderDebugArtifactWriter::Write(const std::filesystem::path& relativePath, std::span<const std::byte> contents)
{
	Files::WriteFileBytes(m_directory / relativePath, contents);
	const std::string hash = Hash::Sha256Hex(contents);
	m_fileHashes[relativePath.generic_string()] = hash;
	return hash;
}

std::string ShaderDebugArtifactWriter::Write(const std::filesystem::path& relativePath, std::string_view contents)
{
	auto text = Write(relativePath, std::as_bytes(std::span(contents)));
	return text;
}

std::string ShaderDebugArtifactWriter::WriteJob(const ShaderCompileJob& job, const ShaderCompileResult& result)
{
	const ShaderRegistrationDesc& shader = job.Shader.Registration;
	const bool bDxil = IsDxilTarget(job.Target);
	const auto shaderTargetName = GetShaderTargetName(job.Target);
	const std::filesystem::path bundle = std::format("{}-{}", shader.ShaderName, shaderTargetName);
	const std::filesystem::path compilerInput = bundle / "compiler-input.hlsl";

	std::vector<std::string> replay = BuildDxcArguments(job);
	replay.insert(replay.begin(), "dxc.exe");

	// Run from the bundle, the exported sources stand in for the virtual root.
	replay.insert(replay.end(), {"-I", "../sources", compilerInput.filename().string()});

	const std::string codeSha256 = Write(bundle / (bDxil ? "shader.dxil" : "shader.spv"), std::as_bytes(std::span(result.Bytecode)));
	const std::string compilerInputSha256 = Write(compilerInput, job.Source);

	const nlohmann::json request{
		{"shaderType", shader.ShaderName},
		{"shaderTypeId", Formatting::FormatHexUInt64(shader.TypeId)},
		{"sourcePath", shader.SourcePath},
		{"entryPoint", shader.EntryPoint},
		{"stage", GetShaderStagePrefix(shader.Stage)},
		{"target", GetShaderTargetName(job.Target)},
		{"compileInputHash", Formatting::FormatHexUInt64(result.InputHash)},
		{"codeSha256", codeSha256},
		{"compilerInputPath", compilerInput.generic_string()},
		{"compilerInputSha256", compilerInputSha256},
		{"compilerOutput", result.CompilerOutput},
		{"replayArguments", replay},
		{"optimized", job.Settings.bEnableOptimizations},
		{"debugInformation", bDxil ? "full-pdb" : "embedded-spirv"},
		{"symbolName", result.SymbolName},
		{"sources", result.Dependencies}};

	Write(bundle / "disassembly.txt", result.Disassembly);
	if (bDxil)
	{
		Write(bundle / result.SymbolName, std::as_bytes(std::span(result.Symbols)));
	}

	const std::filesystem::path requestPath = bundle / "compile-request.json";
	const auto requestText = request.dump();
	Write(requestPath, requestText);
	auto writeJob = requestPath.generic_string();
	return writeJob;
}

std::filesystem::path ShaderDebugArtifactWriter::StageManifest(
	const ShaderCookPlan& plan,
	std::span<const ShaderCompileResult> results,
	const ShaderSourceSnapshot& snapshot,
	const std::filesystem::path& mapPath,
	const std::filesystem::path& libraryPath,
	SparkleTools::StagedFileSet& stagedFiles)
{
	const ShaderCompilerInputFile& executable = plan.Toolchain.Files.front();
	const std::map<std::string, std::string, std::less<>>& sources = snapshot.GetFiles();

	{
		const std::optional<std::string> receipt = ReadShaderSourceReceipt(executable.Sha256, sources);
		const bool bHasReceipt = static_cast<bool>(receipt);
		if (bHasReceipt)
		{
			Write("product-receipt.json", *receipt);
		}
	}

	for (const auto& [path, contents] : sources)
	{
		Write("sources" / std::filesystem::path(path).relative_path(), contents);
	}

	auto modules = nlohmann::json::object();
	for (const ShaderCompilerInputFile& module : plan.Toolchain.Files)
	{
		modules[module.Name] = module.Sha256;
	}

	auto jobs = nlohmann::json::array();
	for (std::size_t index = 0; index < results.size(); ++index)
	{
		auto artifact = WriteJob(plan.Jobs[index], results[index]);
		jobs.push_back(std::move(artifact));
	}

	const nlohmann::json document{
		{"scope", plan.bFullCatalog ? "registered-catalog" : "compiled-selection"},
		{"globalShaderMapSha256", Hash::Sha256Hex(mapPath)},
		{"cookedShaderLibrarySha256", Hash::Sha256Hex(libraryPath)},
		{"shaderCompilerExecutableSha256", executable.Sha256},
		{"compilerModules", modules},
		{"jobs", jobs},
		{"files", m_fileHashes}};

	const SparkleTools::StagedFile manifest = stagedFiles.StageFile(m_directory / "shader-export.json");
	const std::string text = document.dump();
	Files::WriteFileBytes(manifest.StagedPath, std::as_bytes(std::span(text)));
	return manifest.FinalPath;
}
