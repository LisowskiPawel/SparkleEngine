// Records which build and which cooked shaders a GPU crash belongs to.

#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashIdentity.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/Sha256Hash.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Core/RhiBackendApi.h"

#include <initializer_list>
#include <nlohmann/json.hpp>
#include <span>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogGpuCrashIdentity, "RHI.GpuCrash.Inputs");

static constexpr std::size_t MaximumReceiptBytes = 32u * 1024u * 1024u;

static nlohmann::json ReadMatchingReceipt(
	const std::filesystem::path& path,
	std::initializer_list<std::string_view> fields,
	std::initializer_list<std::pair<std::string_view, std::string_view>> expected)
{
	std::error_code error;
	const bool bExists = std::filesystem::exists(path, error);
	if (!bExists)
	{
		return {};
	}

	try
	{
		const auto text = Files::ReadFileText(path, MaximumReceiptBytes);
		const nlohmann::json document = nlohmann::json::parse(text);
		nlohmann::json receipt;
		for (const std::string_view field : fields)
		{
			const bool bContains = document.contains(field);
			if (bContains)
			{
				receipt[std::string(field)] = document.at(std::string(field));
			}
		}

		for (const auto& [key, hash] : expected)
		{
			const bool bAtDiffers = receipt.at(std::string(key)) != hash;
			if (bAtDiffers)
			{
				return {};
			}
		}

		receipt["receiptSha256"] = Hash::Sha256Hex(std::as_bytes(std::span(text)));
		return receipt;
	}
	catch (const std::exception& failure)
	{
		SPDLOG_LOGGER_WARN(LogGpuCrashIdentity, "Cannot read diagnostic provenance: {}", failure.what());
	}

	return {};
}

static bool AddMatchingShaderExport(nlohmann::json& identity, const RhiGpuCrashPaths& paths)
{
	const auto mapHash = Hash::Sha256Hex(paths.GlobalShaderMap);
	const auto libraryHash = Hash::Sha256Hex(paths.CookedShaderLibrary);
	const auto& symbols = paths.CookedShaderSymbolsRoot;
	const Files::DirectoryReadLock symbolsLock(symbols);
	for (const auto& cook : std::filesystem::directory_iterator(symbols))
	{
		const auto path = cook.path() / "shader-export.json";
		const bool bContains = static_cast<bool>(symbolsLock.Contains(path));
		if (!bContains)
		{
			continue;
		}

		const auto receipt = ReadMatchingReceipt(path, {"globalShaderMapSha256", "cookedShaderLibrarySha256"}, {{"globalShaderMapSha256", mapHash}, {"cookedShaderLibrarySha256", libraryHash}});
		const bool bReceiptNull = receipt.is_null();
		if (!bReceiptNull)
		{
			const auto& nativePath = path.native();
			identity["shaderExportPath"] = Strings::ToNarrow(nativePath);
			identity["shaderExportSha256"] = receipt.at("receiptSha256");
			identity["globalShaderMapSha256"] = mapHash;
			identity["cookedShaderLibrarySha256"] = libraryHash;

			return true;
		}
	}

	return false;
}

nlohmann::json ResolveGpuCrashLaunchIdentity(RhiBackendApi api, const RhiGpuCrashPaths& paths, std::unique_ptr<Files::DirectoryReadLock>& shaderFilesLock)
{
	const auto executable = Filesystem::GetExecutablePath();
	const auto executableHash = Hash::Sha256Hex(executable);
	const auto path = executable.parent_path() / "gpu-crash-product.json";
	auto identity = ReadMatchingReceipt(
		path,
		{"product", "profile", "revision", "sourceInputsSha256", "executableSha256", "cpuPdbPath", "cpuPdbSha256", "cpuPdbGuid", "cpuPdbAge"},
		{{"executableSha256", executableHash}});
	const bool bIdentityNull = identity.is_null();
	if (bIdentityNull)
	{
		identity = {{"executableSha256", executableHash}, {"product", Strings::ToNarrow(executable.stem().native())}};
	}

	identity["graphicsApi"] = RhiBackendApiToString(api);
	identity["aftermathRuntimeSha256"] = SPARKLE_AFTERMATH_RUNTIME_SHA256;

	try
	{
		const bool bIsDirectory = std::filesystem::is_directory(paths.CookedShaderSymbolsRoot);
		if (bIsDirectory)
		{
			auto cookedShadersLock = std::make_unique<Files::DirectoryReadLock>(paths.CookedShaderRoot);
			const bool bAddMatchingShaderExport = AddMatchingShaderExport(identity, paths);
			if (bAddMatchingShaderExport)
			{
				shaderFilesLock = std::move(cookedShadersLock);
			}
		}
	}
	catch (const std::exception& failure)
	{
		SPDLOG_LOGGER_WARN(LogGpuCrashIdentity, "Could not associate shader symbols with this crash session: {}", failure.what());
	}

	return identity;
}
