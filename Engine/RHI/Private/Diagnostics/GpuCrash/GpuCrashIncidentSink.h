#pragma once

#include "Diagnostics/GpuCrash/GpuCrashArtifact.h"

#include <nlohmann/json.hpp>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <map>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

class GpuCrashIncidentSink final
{
public:
	GpuCrashIncidentSink(const std::filesystem::path& outputRoot, std::string incidentId, nlohmann::json identity);
	~GpuCrashIncidentSink();

	void Enqueue(RhiGpuCrashArtifactId id, std::span<const std::byte> bytes) noexcept;
	void MarkIncomplete() noexcept;

	void BeginCollection(std::int64_t nativeFailure) noexcept;
	void Finalize(bool bSdkFinished, bool bTimedOut, std::int64_t nativeFailure) noexcept;
	bool WaitUntilSettled(std::chrono::steady_clock::time_point deadline) noexcept;

private:
	struct Payload final
	{
		RhiGpuCrashArtifactId Id;
		std::vector<std::byte> Bytes;
	};

	struct FileReceipt final
	{
		std::string Sha256;
		std::size_t Bytes = 0;
	};

	void RunWriter() noexcept;
	void PublishFinalIncident() noexcept;

	void WritePayload(const Payload& payload);
	std::string BuildManifest(std::string_view state);
	void WriteManifest(std::string_view state);
	void RemoveUnusedSlot() noexcept;
	void ReserveSlot(const std::filesystem::path& root);
	static void WriteDurableFile(const std::filesystem::path& path, std::span<const std::byte> bytes);
	static std::string BuildFileName(RhiGpuCrashArtifactId id);

	static constexpr std::size_t MaximumPayloads = 256;
	static constexpr std::size_t MaximumQueuedBytes = 256u * 1024u * 1024u;
	static constexpr std::size_t MaximumIncidentBytes = 1024u * 1024u * 1024u;
	static constexpr std::size_t MaximumFiles = 65'536;
	static constexpr std::size_t MetadataAllowance = 64u * 1024u * 1024u;

	std::filesystem::path m_directory;
	std::string m_identity;
	nlohmann::json m_candidate;
	std::map<std::string, FileReceipt> m_files;
	std::size_t m_writtenBytes = 0;

	std::mutex m_mutex;
	std::condition_variable m_workChanged;
	std::array<Payload, MaximumPayloads> m_queue;
	std::size_t m_head = 0;
	std::size_t m_count = 0;
	std::size_t m_outstandingCount = 0;
	std::size_t m_outstandingBytes = 0;
	std::atomic_bool m_bIncomplete{false};
	std::atomic_bool m_bWriteFailed{false};
	bool m_bPublishCollection = false;
	bool m_bFinalizing = false;
	bool m_bSettled = false;
	bool m_bSdkFinished = false;
	bool m_bTimedOut = false;
	std::int64_t m_nativeFailure = 0;
	bool m_bHasDump = false;
	std::thread m_writer;
};
