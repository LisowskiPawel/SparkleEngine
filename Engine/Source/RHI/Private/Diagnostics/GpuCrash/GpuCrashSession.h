// Owns GPU crash reporting from before device creation until the device is gone.

#pragma once

#include "Core/Public/Files/DirectoryReadLock.h"
#include "Diagnostics/GpuCrash/AftermathCrashDumps.h"
#include "Diagnostics/GpuCrash/GpuCrashMarkers.h"
#include "RHI/Public/Diagnostics/RhiGpuCrash.h"

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <span>
#include <string>

class GpuCrashIncidentSink;

class GpuCrashSession final
{
public:
	GpuCrashSession(RhiBackendApi api, const RhiGpuCrashPaths& paths);
	~GpuCrashSession();
	static GpuCrashSession* Current() noexcept;

	const AftermathCrashDumps& Aftermath() const noexcept { return m_aftermath; }

	GpuCrashMarkers& Markers() noexcept { return m_markers; }

	void Incomplete() noexcept;
	void Enqueue(std::string name, std::span<const std::byte> bytes) noexcept;

	bool BeginLoss() noexcept;
	void Finish(std::int64_t nativeFailure = 0) noexcept;

private:
	static void GFSDK_AFTERMATH_CALL DumpCallback(const void* data, std::uint32_t size, void* user) noexcept;
	static void GFSDK_AFTERMATH_CALL DebugCallback(const void* data, std::uint32_t size, void* user) noexcept;
	static void GFSDK_AFTERMATH_CALL DescriptionCallback(PFN_GFSDK_Aftermath_AddGpuCrashDumpDescription add, void* user) noexcept;
	static void GFSDK_AFTERMATH_CALL MarkerCallback(const void* marker, std::uint32_t size, void* user, PFN_GFSDK_Aftermath_ResolveMarker resolve) noexcept;

	void Settle(std::int64_t nativeFailure) noexcept;

	AftermathCrashDumps m_aftermath;
	GpuCrashMarkers m_markers;

	std::once_flag m_settleOnce;
	std::unique_ptr<GpuCrashIncidentSink> m_sink;
	std::unique_ptr<Files::DirectoryReadLock> m_shaderFilesLock;
	std::atomic<bool> m_bLossClaimed{false};
	std::string m_incidentId;

	std::chrono::steady_clock::time_point m_lossDeadline;
};
