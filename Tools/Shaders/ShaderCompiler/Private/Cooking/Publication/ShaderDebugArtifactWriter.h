#pragma once

#include "Core/Public/Files/FileSetPublication.h"

#include <string_view>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <map>
#include <optional>
#include <span>

struct ShaderCookPipelinePlan;
struct ShaderCompileJob;
struct ShaderCompileInvocation;
struct ShaderCompileRequest;
struct ShaderReflection;
struct ShaderCompileResult;
class ShaderCompileBatch;
class GlobalShaderMap;
class CookedShaderLibrary;

class ShaderDebugArtifactWriter final
{
public:
	explicit ShaderDebugArtifactWriter(const std::filesystem::path& rootDirectory);

	Files::FilePublication StageManifest(
	    const ShaderCookPipelinePlan& plan,
	    const ShaderCompileBatch& compileResults,
	    const GlobalShaderMap& map,
	    const CookedShaderLibrary& library,
	    const std::filesystem::path& mapPath,
	    const std::filesystem::path& libraryPath);

private:
	struct FileReceipt
	{
		std::string Sha256;
		std::uint64_t Bytes;
	};

	std::string WriteJob(const ShaderCompileJob& job, const ShaderCompileResult& result);
	std::filesystem::path WriteInvocation(const std::filesystem::path& argsPath, const ShaderCompileInvocation& invocation);
	std::string WriteBytes(const std::filesystem::path& relativePath, std::span<const std::byte> contents);
	std::string WriteText(const std::filesystem::path& relativePath, std::string_view contents);
	static std::string BuildReflectionJson(const ShaderReflection& reflection);
	static std::string HashFile(const std::filesystem::path& path);

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	void RecordSourceCandidate(std::string_view executableHash);
	void VerifyCapturedSource(const ShaderCompileRequest& request, std::string_view virtualPath, std::string_view hash) const;
#endif

	std::filesystem::path m_directory;
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	std::map<std::wstring, std::optional<std::string>> m_sourceFileHashes;
#endif
	std::map<std::string, FileReceipt> m_files;
};
