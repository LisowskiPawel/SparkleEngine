#include "Cooking/Publication/ShaderSourceReceipt.h"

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
	const auto& root = Filesystem::GetWorkspaceRootPath();
	for (const auto& file : sourceFiles)
	{
		const auto path = root / Strings::ToWide(file.at("Path").get<std::string>());
		if (!Paths::IsUnderRoot(path, root))
		{
			throw Diagnostics::Error("Source receipt escapes the workspace.");
		}
		const auto& expected = file.at("Sha256");
		const bool bExists = std::filesystem::exists(path);
		const bool bUnchanged = expected.is_null() ? !bExists : bExists && Hash::Sha256Hex(path) == expected.get<std::string>();
		if (!bUnchanged)
		{
			throw Diagnostics::Error("Source changed since the diagnostic compiler build; rebuild the candidate.");
		}
		if (bExists)
		{
			hashes.emplace(Paths::MakePathKey(path), expected.get<std::string>());
		}
	}
	return hashes;
}

std::optional<std::string> ReadShaderSourceReceipt(std::string_view executableHash, const std::map<std::string, std::string, std::less<>>& capturedSources)
try
{
	const auto receiptPath = Filesystem::GetExecutablePath().parent_path() / "gpu-crash-product.json";
	const auto receiptText = Files::ReadFileText(receiptPath);
	const auto receipt = nlohmann::json::parse(receiptText);
	nlohmann::json identity;
	for (const char* key : {"product", "profile", "variant", "revision", "sourceInputsSha256", "executableSha256"})
	{
		identity[key] = receipt.at(key).get<std::string>();
	}
	if (identity.at("executableSha256") != executableHash)
	{
		throw Diagnostics::Error("Compiler source receipt does not identify this executable.");
	}

	const auto sourceHashes = VerifySourceFiles(receipt.at("sourceFiles"));
	for (const auto& [virtualPath, contents] : capturedSources)
	{
		const auto physicalPath = ShaderSourceMounts::ResolvePhysicalPath(virtualPath);
		const auto source = sourceHashes.find(Paths::MakePathKey(physicalPath));
		if (source == sourceHashes.end() || source->second != Hash::Sha256Hex(std::as_bytes(std::span(contents))))
		{
			throw Diagnostics::Error("Captured shader source does not belong to the diagnostic source candidate.");
		}
	}
	return identity.dump();
}
catch (const nlohmann::json::exception& error)
{
	throw Diagnostics::Error(std::string("Compiler source receipt is invalid: ") + error.what());
}

#else

std::optional<std::string> ReadShaderSourceReceipt(std::string_view, const std::map<std::string, std::string, std::less<>>&)
{
	return std::nullopt;
}

#endif
