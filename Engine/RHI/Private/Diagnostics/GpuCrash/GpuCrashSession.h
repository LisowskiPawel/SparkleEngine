#pragma once

#include "Diagnostics/GpuCrash/AftermathCrashDumps.h"
#include "Diagnostics/GpuCrash/GpuCrashArtifact.h"
#include "Diagnostics/GpuCrash/GpuCrashMarkers.h"
#include "Diagnostics/RhiGpuCrash.h"

#include <array>
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <span>
#include <string_view>

namespace Files
{
	class FileSetReadScope;
}

class GpuCrashIncidentSink;

class GpuCrashSession final
{
public:
	explicit GpuCrashSession(ERhiBackendApi api, const RhiGpuCrashLaunch& launch);
	~GpuCrashSession();
	static GpuCrashSession* Current() noexcept;

	const AftermathCrashDumps& Aftermath() const noexcept { return m_aftermath; }

	GpuCrashMarkers& Markers() noexcept { return m_markers; }

	void Incomplete() noexcept;
	void Enqueue(RhiGpuCrashArtifactId id, std::span<const std::byte> bytes) noexcept;
	void RecordShaderIdentity(std::span<const std::byte> code, std::uint64_t nativeHash, bool bHashAvailable, const GFSDK_Aftermath_ShaderDebugName* debugName) noexcept;

	bool BeginLoss(std::int64_t nativeFailure) noexcept;
	void FinishLoss(std::int64_t nativeFailure) noexcept;
	void Shutdown() noexcept;

private:
	class SinkBorrow final
	{
	public:
		explicit SinkBorrow(GpuCrashSession& session) noexcept;
		~SinkBorrow();
		SinkBorrow(const SinkBorrow&) = delete;
		SinkBorrow& operator=(const SinkBorrow&) = delete;
		GpuCrashIncidentSink* Get() const noexcept;

	private:
		GpuCrashSession& m_session;
		GpuCrashIncidentSink* m_sink = nullptr;
	};

	static void GFSDK_AFTERMATH_CALL DumpCallback(const void* data, std::uint32_t size, void* user) noexcept;
	static void GFSDK_AFTERMATH_CALL DebugCallback(const void* data, std::uint32_t size, void* user) noexcept;
	static void GFSDK_AFTERMATH_CALL DescriptionCallback(PFN_GFSDK_Aftermath_AddGpuCrashDumpDescription add, void* user) noexcept;
	static void GFSDK_AFTERMATH_CALL MarkerCallback(const void* marker, std::uint32_t size, void* user, PFN_GFSDK_Aftermath_ResolveMarker resolve) noexcept;

	void Settle(bool bLoss, std::int64_t nativeFailure) noexcept;
	bool CloseArtifactIntake(std::chrono::steady_clock::time_point deadline) noexcept;

	AftermathCrashDumps m_aftermath;
	GpuCrashMarkers m_markers;

	std::once_flag m_settleOnce;
	mutable std::mutex m_sinkMutex;
	std::unique_ptr<GpuCrashIncidentSink> m_sink;
	std::unique_ptr<Files::FileSetReadScope> m_shaderPublication;
	std::size_t m_borrows = 0;
	bool m_bAccepting = true;
	std::atomic<bool> m_bLossClaimed{false};
	std::atomic<std::uint64_t> m_shaderSequence{0};
	std::array<char, 37> m_incidentId{};

	std::chrono::steady_clock::time_point m_lossDeadline;
};
