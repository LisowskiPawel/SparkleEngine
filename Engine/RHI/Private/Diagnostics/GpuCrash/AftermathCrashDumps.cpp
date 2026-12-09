#include "PCH.h"

#include "Diagnostics/GpuCrash/AftermathCrashDumps.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Hash/FileHash.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Core/Public/Paths/FileSystemPaths.h"

#include <array>
#include <filesystem>
#include <format>
#include <thread>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogAftermathCrashDumps, "RHI.GpuCrash.Aftermath");

static std::filesystem::path ResolveStagedAftermathPath()
{
	const auto profile = Filesystem::GetExecutableDirectory();
	const auto binaries = profile.parent_path();
	const auto projects = binaries.parent_path().parent_path();
	if (binaries.filename() != "Binaries" || projects.filename() != "Projects")
	{
		throw Diagnostics::Error("Aftermath requires the staged product Binaries layout.");
	}
	return projects.parent_path() / "Engine/Binaries/Aftermath" / profile.filename() / "GFSDK_Aftermath_Lib.x64.dll";
}

static bool MatchesPinnedAftermathRuntime(const std::filesystem::path& path)
{
	Hash::Sha256Digest hash;
	std::string error;
	return Hash::TrySha256File(path, hash, error) && Hash::Sha256ToHex(hash) == SPARKLE_AFTERMATH_RUNTIME_SHA256;
}

static void VerifyLoadedAftermathRuntime(HMODULE library, const std::filesystem::path& stagedPath)
{
	std::array<wchar_t, 32'768> loadedPath{};
	const DWORD count = GetModuleFileNameW(library, loadedPath.data(), static_cast<DWORD>(loadedPath.size()));
	const bool bLoadedPathValid = count != 0 && count < loadedPath.size();
	const bool bMatchesStagedPath = bLoadedPathValid && std::filesystem::equivalent(stagedPath, loadedPath.data());
	if (!bMatchesStagedPath || !MatchesPinnedAftermathRuntime(loadedPath.data()))
	{
		throw Diagnostics::Error("Loaded Aftermath DLL identity changed or resolved to another file.");
	}
}

AftermathCrashDumps::~AftermathCrashDumps()
{
	if (m_library != nullptr)
	{
		FreeLibrary(m_library);
	}
}

void AftermathCrashDumps::LoadStagedRuntime()
{
	const auto path = ResolveStagedAftermathPath();
	if (!MatchesPinnedAftermathRuntime(path))
	{
		throw Diagnostics::Error("Aftermath DLL does not match the pinned input receipt.");
	}

	m_library = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
	if (m_library == nullptr)
	{
		throw Diagnostics::Error("Cannot load the admitted Aftermath DLL and its dependencies.");
	}

	VerifyLoadedAftermathRuntime(m_library, path);

	m_enable = reinterpret_cast<PFN_GFSDK_Aftermath_EnableGpuCrashDumps>(RequireExport("GFSDK_Aftermath_EnableGpuCrashDumps"));
	m_disable = reinterpret_cast<PFN_GFSDK_Aftermath_DisableGpuCrashDumps>(RequireExport("GFSDK_Aftermath_DisableGpuCrashDumps"));
	m_status = reinterpret_cast<PFN_GFSDK_Aftermath_GetCrashDumpStatus>(RequireExport("GFSDK_Aftermath_GetCrashDumpStatus"));
	m_debugIdentifier = reinterpret_cast<PFN_GFSDK_Aftermath_GetShaderDebugInfoIdentifier>(RequireExport("GFSDK_Aftermath_GetShaderDebugInfoIdentifier"));
}

void AftermathCrashDumps::Enable(ERhiBackendApi api, const AftermathCrashCallbacks& callbacks)
{
	HMODULE callbackModule = nullptr;
	const bool bPinned = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<const wchar_t*>(callbacks.Dump), &callbackModule);

	if (!bPinned)
	{
		throw Diagnostics::Error("Cannot retain GPU crash callback code for the process lifetime.");
	}

	const auto watched = api == ERhiBackendApi::D3D12 ? GFSDK_Aftermath_GpuCrashDumpWatchedApiFlags_DX : GFSDK_Aftermath_GpuCrashDumpWatchedApiFlags_Vulkan;

	const auto result = m_enable(
	    GFSDK_Aftermath_Version_API,
	    watched,
	    GFSDK_Aftermath_GpuCrashDumpFeatureFlags_Default,
	    callbacks.Dump,
	    callbacks.ShaderDebug,
	    callbacks.Describe,
	    callbacks.ResolveMarker,
	    callbacks.User);

	if (result != GFSDK_Aftermath_Result_Success)
	{
		// Even a failed enable has no callback-quiescence guarantee.
		Diagnostics::Fatal(LogAftermathCrashDumps, __FILE__, __LINE__, "Aftermath crash collection could not be enabled; requested launch rejected.");
	}
}

bool AftermathCrashDumps::WaitForDump(std::chrono::steady_clock::time_point deadline) const noexcept
{
	while (std::chrono::steady_clock::now() < deadline)
	{
		GFSDK_Aftermath_CrashDump_Status status;
		const auto result = m_status(&status);
		if (result != GFSDK_Aftermath_Result_Success || status == GFSDK_Aftermath_CrashDump_Status_CollectingDataFailed)
		{
			return false;
		}
		if (status == GFSDK_Aftermath_CrashDump_Status_Finished)
		{
			return true;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	return false;
}

bool AftermathCrashDumps::Disable() const noexcept
{
	return m_disable() == GFSDK_Aftermath_Result_Success;
}

FARPROC AftermathCrashDumps::RequireExport(const char* name) const
{
	const auto function = GetProcAddress(m_library, name);
	if (function == nullptr)
	{
		throw Diagnostics::Error(std::format("Aftermath is missing required export {}.", name));
	}
	return function;
}

bool AftermathCrashDumps::ReadShaderDebugIdentifier(const void* data, std::uint32_t size, GFSDK_Aftermath_ShaderDebugInfoIdentifier& id) const noexcept
{
	const bool bHasPayload = data != nullptr && size != 0;
	return bHasPayload && m_debugIdentifier(GFSDK_Aftermath_Version_API, data, size, &id) == GFSDK_Aftermath_Result_Success;
}
