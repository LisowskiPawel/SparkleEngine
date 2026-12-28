// Ties exported shader sources to the source revision the diagnostic compiler was built from.

#include "Cooking/Artifacts/ShaderDebugArtifactWriter.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Compiler/ShaderSourceMounts.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/Sha256Hash.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <nlohmann/json.hpp>

#include <span>

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING

// A null hash records a source that was absent when the compiler was built.
static std::map<std::wstring, std::string> VerifySourceFiles(const nlohmann::json& sourceFiles)
{
	std::map<std::wstring, std::string> hashes;
	const std::filesystem::path& root = Filesystem::GetWorkspaceRootPath();
	for (const nlohmann::json& file : sourceFiles)
	{
		const auto pathString = file.at("Path").get<std::string>();
		const std::filesystem::path path = root / Strings::ToWide(pathString);
		const bool bIsUnderRoot = Paths::IsUnderRoot(path, root);
		if (!bIsUnderRoot)
		{
			throw Diagnostics::Error("Source receipt escapes the workspace.");
		}

		const nlohmann::json& expected = file.at("Sha256");
		const bool bExists = std::filesystem::exists(path);
		const bool bUnchanged = expected.is_null() ? !bExists : bExists && Hash::Sha256Hex(path) == expected.get<std::string>();
		if (!bUnchanged)
		{
			throw Diagnostics::Error("Source changed since the diagnostic compiler build; rebuild the candidate.");
		}

		if (bExists)
		{
			const auto pathKey = Paths::MakePathKey(path);
			const auto contentHash = expected.get<std::string>();
			hashes.emplace(pathKey, contentHash);
		}
	}

	return hashes;
}

std::optional<std::string> ReadShaderSourceReceipt(std::string_view executableHash, const std::map<std::string, std::string, std::less<>>& capturedSources)
{
	try
	{
		const std::filesystem::path receiptPath = Filesystem::GetExecutablePath().parent_path() / "gpu-crash-product.json";
		const std::string receiptText = Files::ReadFileText(receiptPath);
		const nlohmann::json receipt = nlohmann::json::parse(receiptText);

		nlohmann::json identity;
		for (const char* key : {"product", "profile", "variant", "revision", "sourceInputsSha256", "executableSha256"})
		{
			identity[key] = receipt.at(key).get<std::string>();
		}

		const bool bAtDiffers = identity.at("executableSha256") != executableHash;
		if (bAtDiffers)
		{
			throw Diagnostics::Error("Compiler source receipt does not identify this executable.");
		}

		const auto& sourceFiles = receipt.at("sourceFiles");
		const std::map<std::wstring, std::string> sourceHashes = VerifySourceFiles(sourceFiles);
		for (const auto& [virtualPath, contents] : capturedSources)
		{
			const std::filesystem::path physicalPath = ShaderSourceMounts::ResolvePhysicalPath(virtualPath);
			const auto physicalPathKey = Paths::MakePathKey(physicalPath);
			const auto source = sourceHashes.find(physicalPathKey);
			const bool bBelongsToCandidate = source != sourceHashes.end() && source->second == Hash::Sha256Hex(std::as_bytes(std::span(contents)));
			if (!bBelongsToCandidate)
			{
				throw Diagnostics::Error("Captured shader source does not belong to the diagnostic source candidate.");
			}
		}

		auto shaderSourceReceipt = identity.dump();
		return shaderSourceReceipt;
	}
	catch (const nlohmann::json::exception& error)
	{
		throw Diagnostics::Error(std::string("Compiler source receipt is invalid: ") + error.what());
	}
}

#else

std::optional<std::string> ReadShaderSourceReceipt(std::string_view, const std::map<std::string, std::string, std::less<>>&)
{
	return std::nullopt;
}

#endif
