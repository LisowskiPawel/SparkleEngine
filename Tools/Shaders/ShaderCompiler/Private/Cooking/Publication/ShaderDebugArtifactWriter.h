#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <span>
#include <string>
#include <string_view>

namespace Files
{
	class FileSetPublisher;
}

struct ShaderCompileJob;
struct ShaderCompileResult;
struct ShaderCookPlan;
class ShaderSourceSnapshot;

// Exports the exact code, symbols, source and compiler input behind one cook into a fresh directory.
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
		Files::FileSetPublisher& publisher);

private:
	std::string WriteJob(const ShaderCompileJob& job, const ShaderCompileResult& result);
	std::string Write(const std::filesystem::path& relativePath, std::span<const std::byte> contents);
	std::string Write(const std::filesystem::path& relativePath, std::string_view contents);

	std::filesystem::path m_directory;
	std::map<std::string, std::string> m_fileHashes;
};
