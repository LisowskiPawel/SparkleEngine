#include "Core/Public/Hash/FileHash.h"

#include "Cooking/Publication/ShaderDebugArtifactWriter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Cooking/Compilation/ShaderCompileBatch.h"
#include "Cooking/Planning/ShaderCookPipelinePlan.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"

#include "Compiler/ShaderCompilerToolchain.h"
#include <chrono>
#include <format>
#include <cstring>
#include <utility>
#include <nlohmann/json.hpp>

ShaderDebugArtifactWriter::ShaderDebugArtifactWriter(const std::filesystem::path& rootDirectory)
{
	const auto cookId = std::chrono::steady_clock::now().time_since_epoch().count();
	m_directory = std::filesystem::absolute(rootDirectory) / std::format("cook-{}", cookId);
	std::filesystem::create_directories(m_directory.parent_path());
	if (!std::filesystem::create_directory(m_directory))
	{
		throw Diagnostics::Error("Shader debug export requires a fresh output directory.");
	}
}

std::string ShaderDebugArtifactWriter::HashFile(const std::filesystem::path& path)
{
	Hash::Sha256Digest digest;
	std::string error;
	if (!Hash::TrySha256File(path, digest, error))
	{
		throw Diagnostics::Error(error);
	}
	return Hash::Sha256ToHex(digest);
}

std::string ShaderDebugArtifactWriter::WriteBytes(const std::filesystem::path& relativePath, std::span<const std::byte> contents)
{
	std::string hash;
	std::string error;
	if (!Hash::TrySha256Hex(contents, hash, error))
	{
		throw Diagnostics::Error(error);
	}
	const std::string relativeName = relativePath.generic_string();
	const auto [entry, bInserted] = m_files.try_emplace(relativeName, hash, contents.size());
	const bool bMatchingArtifact = entry->second.Sha256 == hash && entry->second.Bytes == contents.size();
	if (!bInserted && !bMatchingArtifact)
	{
		throw Diagnostics::Error("Shader debug export contains conflicting bytes for the same source or artifact.");
	}
	if (bInserted && !Files::TryWriteAllBytes(m_directory / relativePath, contents, error))
	{
		throw Diagnostics::Error(error);
	}
	return hash;
}

std::string ShaderDebugArtifactWriter::WriteText(const std::filesystem::path& path, std::string_view contents)
{
	return WriteBytes(path, std::as_bytes(std::span(contents.data(), contents.size())));
}

static void ValidateDebugExportJob(const ShaderCompileJob& job, const ShaderCompileResult& result, std::uint64_t toolchainVersion, const GlobalShaderMap& map, const CookedShaderLibrary& library)
{
	if (toolchainVersion != job.BackendVersion)
	{
		throw Diagnostics::Error("Shader compiler inputs changed before debug publication.");
	}
	const auto* entry = map.Find(job.Request.ShaderType, job.Request.Target);
	if (entry == nullptr || entry->CompileInputHash != job.InputHash)
	{
		throw Diagnostics::Error("Shader debug export does not match its staged runtime entry.");
	}
	const ShaderBytecode code = library.GetBytecode(*library.Find(entry->CodeHash));
	if (code.Size != result.Bytecode.size() || std::memcmp(code.Data, result.Bytecode.data(), code.Size) != 0)
	{
		throw Diagnostics::Error("Shader debug export bytes differ from the staged runtime code.");
	}
}

Files::FilePublication ShaderDebugArtifactWriter::StageManifest(
    const ShaderCookPipelinePlan& plan,
    const ShaderCompileBatch& compileResults,
    const GlobalShaderMap& map,
    const CookedShaderLibrary& library,
    const std::filesystem::path& mapPath,
    const std::filesystem::path& libraryPath)
{
	try
	{
		const auto toolchain = plan.jobs.empty() ? ShaderCompilerToolchain{} : ReadShaderCompilerToolchain();
		const auto executableHash = toolchain.Files.empty() ? HashFile(Filesystem::GetExecutablePath()) : toolchain.Files.front().Sha256;
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		RecordSourceCandidate(executableHash);
#endif
		for (const auto& [path, contents] : plan.sources.GetFiles())
		{
			const auto sourcePath = "sources" / std::filesystem::path(path).relative_path();
			[[maybe_unused]] const auto sha256 = WriteText(sourcePath, contents);
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
			VerifyCapturedSource(path, sha256);
#endif
		}

		auto modules = nlohmann::json::object();
		auto jobs = nlohmann::json::array();
		for (const auto& input : toolchain.Files)
		{
			modules[input.Name] = input.Sha256;
		}

		for (std::size_t index = 0; index < plan.jobs.size(); ++index)
		{
			const auto& job = plan.jobs[index];
			const auto& result = compileResults.GetResultForJob(index);
			ValidateDebugExportJob(job, result, toolchain.Version, map, library);
			jobs.push_back(WriteJob(job, result));
		}

		auto files = nlohmann::json::array();
		for (const auto& [path, receipt] : m_files)
		{
			files.push_back({{"path", path}, {"sha256", receipt.Sha256}, {"bytes", receipt.Bytes}});
		}
		const nlohmann::json document{
		    {"scope", plan.bSelectedFullCatalog ? "registered-catalog" : "compiled-selection"},
		    {"globalShaderMapSha256", HashFile(mapPath)},
		    {"cookedShaderLibrarySha256", HashFile(libraryPath)},
		    {"shaderCompilerExecutableSha256", executableHash},
		    {"compilerModules", std::move(modules)},
		    {"jobs", std::move(jobs)},
		    {"files", std::move(files)},
		    {"nativeShaderIdentifiers", nullptr},
		    {"nvidiaDebugInfoIdentifiers", nullptr},
		    {"cpuPdbIdentity", nullptr}};
		const auto manifest = m_directory / "shader-export.json";
		const auto staged = Files::BuildTemporaryPath(manifest, ".pending");
		std::string error;
		if (!Files::TryWriteAllText(staged, document.dump(), error))
		{
			throw Diagnostics::Error(error);
		}
		return {.StagedPath = staged, .PublishedPath = manifest};
	}
	catch (const nlohmann::json::exception&)
	{
		throw Diagnostics::Error("Shader debug export contains invalid UTF-8 or an unsupported JSON value.");
	}
}
