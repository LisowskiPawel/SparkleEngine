// Loads the NVIDIA Aftermath runtime and turns its GPU crash dumps on and off.

#include "PCH.h"

#include "Diagnostics/GpuCrash/AftermathCrashDumps.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Hash/Sha256Hash.h"
#include "Core/Public/Paths/ExecutablePaths.h"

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
	const bool bInvalidLayout = binaries.filename() != "Binaries" || projects.filename() != "Projects";
	if (bInvalidLayout)
	{
		throw Diagnostics::Error("Aftermath requires the staged product Binaries layout.");
	}

	const auto stagedAftermathPath = projects.parent_path() / "Engine/Binaries/Aftermath" / profile.filename() / "GFSDK_Aftermath_Lib.x64.dll";
	return stagedAftermathPath;
}

static bool MatchesPinnedAftermathRuntime(const std::filesystem::path& path)
{
	const bool bMatchesPinnedAftermathRuntime = Hash::Sha256Hex(path) == SPARKLE_AFTERMATH_RUNTIME_SHA256;
	return bMatchesPinnedAftermathRuntime;
}

AftermathCrashDumps::~AftermathCrashDumps()
{
	const bool bHasLibrary = m_library != nullptr;
	if (bHasLibrary)
	{
		FreeLibrary(m_library);
	}
}

void AftermathCrashDumps::LoadStagedRuntime()
{
	const auto path = ResolveStagedAftermathPath();
	const bool bMatchesPinnedAftermathRuntime = MatchesPinnedAftermathRuntime(path);
	if (!bMatchesPinnedAftermathRuntime)
	{
		throw Diagnostics::Error("Aftermath DLL does not match the pinned input receipt.");
	}

	auto* const pathText = path.c_str();
	m_library = LoadLibraryExW(pathText, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);

	std::array<wchar_t, 32'768> loadedPath{};
	const DWORD count = m_library ? GetModuleFileNameW(m_library, loadedPath.data(), static_cast<DWORD>(loadedPath.size())) : 0;
	const bool bLoadedPathValid = count != 0 && count < loadedPath.size();
	const bool bMatchesStagedPath = bLoadedPathValid && std::filesystem::equivalent(path, loadedPath.data());
	const bool bRuntimeMismatch = !bMatchesStagedPath || !MatchesPinnedAftermathRuntime(loadedPath.data());
	if (bRuntimeMismatch)
	{
		throw Diagnostics::Error("Cannot load Aftermath from the admitted staged DLL.");
	}

	m_disable = reinterpret_cast<PFN_GFSDK_Aftermath_DisableGpuCrashDumps>(RequireExport("GFSDK_Aftermath_DisableGpuCrashDumps"));
	m_status = reinterpret_cast<PFN_GFSDK_Aftermath_GetCrashDumpStatus>(RequireExport("GFSDK_Aftermath_GetCrashDumpStatus"));
	m_debugIdentifier = reinterpret_cast<PFN_GFSDK_Aftermath_GetShaderDebugInfoIdentifier>(RequireExport("GFSDK_Aftermath_GetShaderDebugInfoIdentifier"));
}

void AftermathCrashDumps::Enable(RhiBackendApi api, const AftermathCrashCallbacks& callbacks)
{
	HMODULE callbackModule = nullptr;
	const bool bPinned = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<const wchar_t*>(callbacks.Dump), &callbackModule);
	if (!bPinned)
	{
		throw Diagnostics::Error("Cannot retain GPU crash callback code for the process lifetime.");
	}

	const bool bD3D12 = api == RhiBackendApi::D3D12;
	const bool bUnsupportedApi = !bD3D12 && api != RhiBackendApi::Vulkan;
	if (bUnsupportedApi)
	{
		throw Diagnostics::Error("Aftermath requires the D3D12 or Vulkan backend.");
	}

	const auto watched = bD3D12 ? GFSDK_Aftermath_GpuCrashDumpWatchedApiFlags_DX : GFSDK_Aftermath_GpuCrashDumpWatchedApiFlags_Vulkan;

	const auto enable = reinterpret_cast<PFN_GFSDK_Aftermath_EnableGpuCrashDumps>(RequireExport("GFSDK_Aftermath_EnableGpuCrashDumps"));
	const auto result = enable(
		GFSDK_Aftermath_Version_API,
		watched,
		GFSDK_Aftermath_GpuCrashDumpFeatureFlags_DeferDebugInfoCallbacks,
		callbacks.Dump,
		callbacks.ShaderDebug,
		callbacks.Describe,
		callbacks.ResolveMarker,
		callbacks.User);

	const bool bResultDiffers = result != GFSDK_Aftermath_Result_Success;
	if (bResultDiffers)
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
		const bool bCollectionFailed = result != GFSDK_Aftermath_Result_Success || status == GFSDK_Aftermath_CrashDump_Status_CollectingDataFailed;
		if (bCollectionFailed)
		{
			return false;
		}

		const bool bStatusMatches = status == GFSDK_Aftermath_CrashDump_Status_Finished;
		if (bStatusMatches)
		{
			return true;
		}

		const auto pollingInterval = std::chrono::milliseconds(10);
		std::this_thread::sleep_for(pollingInterval);
	}

	return false;
}

bool AftermathCrashDumps::Disable() const noexcept
{
	const bool bDisable = m_disable() == GFSDK_Aftermath_Result_Success;
	return bDisable;
}

FARPROC AftermathCrashDumps::RequireExport(const char* name) const
{
	const auto function = GetProcAddress(m_library, name);
	const bool bMissingFunction = function == nullptr;
	if (bMissingFunction)
	{
		const std::string message = std::format("Aftermath is missing required export {}.", name);
		throw Diagnostics::Error(message);
	}

	return function;
}

bool AftermathCrashDumps::ReadShaderDebugIdentifier(const void* data, std::uint32_t size, GFSDK_Aftermath_ShaderDebugInfoIdentifier& id) const noexcept
{
	const bool bHasPayload = data != nullptr && size != 0;
	const bool bShaderDebugIdentifier = bHasPayload && m_debugIdentifier(GFSDK_Aftermath_Version_API, data, size, &id) == GFSDK_Aftermath_Result_Success;
	return bShaderDebugIdentifier;
}
