#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashIdentity.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/FileHash.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Core/Public/Json/JsonInputAdmission.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/RhiBackendSelection.h"

#include <algorithm>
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
	std::string text, error;
	if (!Files::TryReadAllText(path, text, error, MaximumReceiptBytes))
	{
		return {};
	}

	try
	{
		Json::InputAdmission admission(text, MaximumReceiptBytes);
		using Event = nlohmann::json::parse_event_t;
		auto receipt = nlohmann::json::parse(
		    text,
		    [&](int depth, Event event, nlohmann::json& value)
		    {
			    admission.ReadEvent(depth, event);
			    if (event == Event::key)
			    {
				    const auto& key = value.get_ref<const std::string&>();
				    const bool bRequested = depth == 1 && std::ranges::find(fields, key) != fields.end();
				    return bRequested && admission.ReadKey(depth, key);
			    }
			    return true;
		    });
		for (const auto& [key, hash] : expected)
		{
			if (receipt.at(std::string(key)) != hash)
			{
				return {};
			}
		}

		std::string receiptHash;
		if (Hash::TrySha256Hex(std::as_bytes(std::span(text)), receiptHash, error))
		{
			receipt["receiptSha256"] = std::move(receiptHash);
			return receipt;
		}
	}
	catch (const std::exception& failure)
	{
		SPDLOG_LOGGER_WARN(LogGpuCrashIdentity.GetLogger(), "Cannot read diagnostic provenance: {}", failure.what());
	}
	return {};
}

static std::string HashInputFile(const std::filesystem::path& path)
{
	Hash::Sha256Digest digest;
	std::string error;
	if (!Hash::TrySha256File(path, digest, error))
	{
		throw Diagnostics::Error(error);
	}
	return Hash::Sha256ToHex(digest);
}

static bool AddMatchingShaderExport(nlohmann::json& identity)
{
	const auto mapHash = HashInputFile(Filesystem::GetGlobalShaderMapPath());
	const auto libraryHash = HashInputFile(Filesystem::GetCookedShaderLibraryPath());
	const auto symbols = Filesystem::GetCookedShaderSymbolsRootPath();
	const Files::FileSetReadScope publication(symbols);
	for (const auto& cook : std::filesystem::directory_iterator(symbols))
	{
		const auto path = cook.path() / "shader-export.json";
		if (!publication.Contains(path))
		{
			continue;
		}

		const auto receipt = ReadMatchingReceipt(path, {"globalShaderMapSha256", "cookedShaderLibrarySha256"}, {{"globalShaderMapSha256", mapHash}, {"cookedShaderLibrarySha256", libraryHash}});
		if (!receipt.is_null())
		{
			identity["shaderExportPath"] = Strings::ToNarrow(path.native());
			identity["shaderExportSha256"] = receipt.at("receiptSha256");
			identity["globalShaderMapSha256"] = mapHash;
			identity["cookedShaderLibrarySha256"] = libraryHash;
			return true;
		}
	}
	return false;
}

nlohmann::json ResolveGpuCrashLaunchIdentity(ERhiBackendApi api, std::unique_ptr<Files::FileSetReadScope>& shaderPublication)
{
	const auto executable = Filesystem::GetExecutablePath();
	const auto executableHash = HashInputFile(executable);
	const auto path = executable.parent_path() / "gpu-crash-product.json";
	auto identity = ReadMatchingReceipt(
	    path,
	    {"product", "profile", "revision", "sourceInputsSha256", "executableSha256", "cpuPdbPath", "cpuPdbSha256", "cpuPdbGuid", "cpuPdbAge"},
	    {{"executableSha256", executableHash}});
	if (identity.is_null())
	{
		identity = {{"executableSha256", executableHash}, {"product", Strings::ToNarrow(executable.stem().native())}};
	}

	identity["graphicsApi"] = RhiBackendApiToString(api);
	identity["aftermathRuntimeSha256"] = SPARKLE_AFTERMATH_RUNTIME_SHA256;

	try
	{
		if (std::filesystem::is_directory(Filesystem::GetCookedShaderSymbolsRootPath()))
		{
			auto publication = std::make_unique<Files::FileSetReadScope>(Filesystem::GetCookedShaderRootPath());
			if (AddMatchingShaderExport(identity))
			{
				shaderPublication = std::move(publication);
			}
		}
	}
	catch (const std::exception& failure)
	{
		SPDLOG_LOGGER_WARN(LogGpuCrashIdentity.GetLogger(), "Could not associate shader symbols with this crash session: {}", failure.what());
	}
	return identity;
}
