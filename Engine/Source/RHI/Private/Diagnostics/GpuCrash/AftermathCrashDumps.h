// Loads the NVIDIA Aftermath runtime and turns its GPU crash dumps on and off.

#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"

#include <GFSDK_Aftermath_GpuCrashDump.h>
#include <GFSDK_Aftermath_GpuCrashDumpDecoding.h>
#include <Windows.h>

#include <chrono>
#include <cstdint>

struct AftermathCrashCallbacks final
{
	PFN_GFSDK_Aftermath_GpuCrashDumpCb Dump;
	PFN_GFSDK_Aftermath_ShaderDebugInfoCb ShaderDebug;
	PFN_GFSDK_Aftermath_GpuCrashDumpDescriptionCb Describe;
	PFN_GFSDK_Aftermath_ResolveMarkerCb ResolveMarker;
	void* User;
};

class AftermathCrashDumps final
{
public:
	AftermathCrashDumps() = default;
	~AftermathCrashDumps();
	AftermathCrashDumps(const AftermathCrashDumps&) = delete;
	AftermathCrashDumps& operator=(const AftermathCrashDumps&) = delete;

	void LoadStagedRuntime();
	void Enable(RhiBackendApi api, const AftermathCrashCallbacks& callbacks);
	bool WaitForDump(std::chrono::steady_clock::time_point deadline) const noexcept;
	bool Disable() const noexcept;

	FARPROC RequireExport(const char* name) const;
	bool ReadShaderDebugIdentifier(const void* data, std::uint32_t size, GFSDK_Aftermath_ShaderDebugInfoIdentifier& id) const noexcept;

private:
	HMODULE m_library = nullptr;
	PFN_GFSDK_Aftermath_DisableGpuCrashDumps m_disable = nullptr;
	PFN_GFSDK_Aftermath_GetCrashDumpStatus m_status = nullptr;
	PFN_GFSDK_Aftermath_GetShaderDebugInfoIdentifier m_debugIdentifier = nullptr;
};
