#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashIdentity.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Hash/FileHash.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Core/Public/Json/JsonInputAdmission.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/RhiBackendSelection.h"

#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <nlohmann/json.hpp>
#include <span>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogGpuCrashIdentity, "RHI.GpuCrash.Inputs");

static constexpr std::size_t MaximumReceiptBytes = 32u * 1024u * 1024u;

static nlohmann::json ReadIdentityFields(std::string_view text, std::initializer_list<std::string_view> fields)
{
	Json::InputAdmission admission(text, MaximumReceiptBytes);
	using Event = nlohmann::json::parse_event_t;
	return nlohmann::json::parse(
	    text,
	    [&](int depth, Event event, nlohmann::json& value)
	    {
		    admission.ReadEvent(depth, event);
		    if (event != Event::key)
		    {
			    return true;
		    }
		    const auto& key = value.get_ref<const std::string&>();
		    return depth == 1 && std::ranges::find(fields, key) != fields.end() && admission.ReadKey(depth, key);
	    });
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

static std::string HashReceipt(std::string_view text)
{
	std::string hash;
	std::string error;
	if (!Hash::TrySha256Hex(std::as_bytes(std::span(text)), hash, error))
	{
		throw Diagnostics::Error(error);
	}
	return hash;
}

static nlohmann::json ReadProductIdentity(const std::filesystem::path& executable, const std::string& executableHash)
{
	const auto path = executable.parent_path() / "gpu-crash-product.json";
	std::string text;
	std::string error;
	if (Files::TryReadAllText(path, text, error, MaximumReceiptBytes))
	{
		try
		{
			auto receipt = ReadIdentityFields(
			    text,
			    {"product", "profile", "revision", "sourceInputsSha256", "dirtyPatchSha256", "executableSha256", "cpuPdbPath", "cpuPdbSha256", "cpuPdbGuid", "cpuPdbAge"});
			if (receipt.is_object() && receipt.contains("executableSha256") && receipt.at("executableSha256") == executableHash)
			{
				receipt["productReceiptPath"] = Strings::ToNarrow(path.native());
				receipt["productReceiptSha256"] = HashReceipt(text);
				return receipt;
			}
		}
		catch (const std::exception&)
		{
			// A diagnostic build can capture without optional symbol provenance.
		}

		SPDLOG_LOGGER_WARN(LogGpuCrashIdentity.GetLogger(), "Ignoring GPU crash product receipt that could not be matched to this executable.");
	}

	return {{"executableSha256", executableHash}, {"product", Strings::ToNarrow(executable.stem().native())}};
}

nlohmann::json ResolveGpuCrashLaunchIdentity(ERhiBackendApi api, const std::filesystem::path& shaderExport)
{
	const auto executable = Filesystem::GetExecutablePath();
	auto identity = ReadProductIdentity(executable, HashInputFile(executable));
	identity["graphicsApi"] = RhiBackendApiToString(api);
	identity["aftermathRuntimeSha256"] = SPARKLE_AFTERMATH_RUNTIME_SHA256;

	if (shaderExport.empty())
	{
		return identity;
	}

	std::string text;
	std::string error;
	if (!shaderExport.is_absolute() || !Files::TryReadAllText(shaderExport, text, error, MaximumReceiptBytes))
	{
		throw Diagnostics::Error("Use an absolute, readable --shader-export manifest.");
	}

	const auto bundle = ReadIdentityFields(text, {"globalShaderMapSha256", "cookedShaderLibrarySha256"});
	const auto mapHash = HashInputFile(Filesystem::GetGlobalShaderMapPath());
	const auto libraryHash = HashInputFile(Filesystem::GetCookedShaderLibraryPath());
	const bool bMatchesMap = bundle.contains("globalShaderMapSha256") && bundle.at("globalShaderMapSha256") == mapHash;
	const bool bMatchesLibrary = bundle.contains("cookedShaderLibrarySha256") && bundle.at("cookedShaderLibrarySha256") == libraryHash;
	if (!bMatchesMap || !bMatchesLibrary)
	{
		throw Diagnostics::Error("The shader export does not match the active cooked shaders. Select the matching export or launch Aftermath without one.");
	}

	identity["shaderExportPath"] = Strings::ToNarrow(shaderExport.native());
	identity["shaderExportSha256"] = HashReceipt(text);
	identity["globalShaderMapSha256"] = mapHash;
	identity["cookedShaderLibrarySha256"] = libraryHash;
	return identity;
}

void GpuCrashSession::RecordShaderIdentity(std::span<const std::byte> code, std::uint64_t nativeHash, bool bHashAvailable, const GFSDK_Aftermath_ShaderDebugName* debugName) noexcept
{
	try
	{
		std::string sha256, error;
		if (!Hash::TrySha256Hex(code, sha256, error))
		{
			Incomplete();
			return;
		}

		nlohmann::json json{
		    {"codeSha256", sha256},
		    {"nativeShaderHash", bHashAvailable ? nlohmann::json(Formatting::FormatHexUInt64(nativeHash)) : nlohmann::json(nullptr)},
		    {"nativeDebugName", nullptr}};

		if (debugName != nullptr)
		{
			const std::size_t debugNameLength = strnlen(debugName->name, sizeof(debugName->name));
			json["nativeDebugName"] = std::string_view(debugName->name, debugNameLength);
		}

		const auto text = json.dump();
		const RhiGpuCrashArtifactId artifact{RhiGpuCrashArtifactKind::ShaderIdentity, m_shaderSequence.fetch_add(1), 0};
		const auto payload = std::as_bytes(std::span(text));
		Enqueue(artifact, payload);
	}
	catch (...)
	{
		Incomplete();
	}
}
