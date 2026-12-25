// Exports the evidence behind one cook for shader debugging: exact code, symbols, sources and compiler inputs.

#pragma once

#include "Core/Public/Files/StagedFileSet.h"

#include <cstddef>
#include <filesystem>
#include <map>
#include <span>
#include <string>
#include <string_view>

struct ShaderCompileJob;
struct ShaderCompileResult;
struct ShaderCookPlan;
class ShaderSourceSnapshot;

// Every export goes into a fresh directory below the root.
class ShaderDebugArtifactWriter final
{
public:
	explicit ShaderDebugArtifactWriter(const std::filesystem::path& rootDirectory);

	std::filesystem::path StageManifest(
		const ShaderCookPlan& plan,
		std::span<const ShaderCompileResult> results,
		const ShaderSourceSnapshot& snapshot,
		const std::filesystem::path& mapPath,
		const std::filesystem::path& libraryPath,
		Files::StagedFileSet& stagedFiles);

private:
	std::string WriteJob(const ShaderCompileJob& job, const ShaderCompileResult& result);
	std::string Write(const std::filesystem::path& relativePath, std::span<const std::byte> contents);
	std::string Write(const std::filesystem::path& relativePath, std::string_view contents);

	std::filesystem::path m_directory;
	std::map<std::string, std::string> m_fileHashes;
};
