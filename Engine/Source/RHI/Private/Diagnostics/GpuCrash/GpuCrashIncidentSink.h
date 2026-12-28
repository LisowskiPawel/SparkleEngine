// Collects everything known about one GPU crash and stores it as an incident.

#pragma once

#include <nlohmann/json.hpp>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <future>
#include <vector>

class GpuCrashIncidentSink final
{
public:
	GpuCrashIncidentSink(const std::filesystem::path& outputRoot, std::string incidentId, nlohmann::json identity);
	~GpuCrashIncidentSink();

	void Enqueue(std::string name, std::span<const std::byte> bytes) noexcept;

	void MarkIncomplete() noexcept { m_bIncomplete.store(true, std::memory_order_relaxed); }

	bool Finish(std::int64_t nativeFailure, bool bSdkFinished, bool bTimedOut, std::chrono::steady_clock::time_point deadline) noexcept;

private:
	struct Payload final
	{
		std::string FileName;
		std::vector<std::byte> Bytes;
	};

	struct CollectionResult final
	{
		std::int64_t NativeFailure;
		bool bSdkFinished;
		bool bTimedOut;
	};

	void RunWriter() noexcept;
	void ReserveSlot(const std::filesystem::path& root);
	void WritePayload(const Payload& payload) noexcept;
	void WriteManifest(const CollectionResult& result) noexcept;
	void RemoveUnusedSlot() noexcept;

	std::filesystem::path m_directory;
	std::string m_identity;
	nlohmann::json m_candidate;
	std::size_t m_fileCount = 0;
	std::size_t m_writtenBytes = 0;
	bool m_bHasDump = false;

	std::mutex m_mutex;
	std::condition_variable m_workChanged;
	std::deque<Payload> m_pending;
	std::optional<CollectionResult> m_result;
	std::size_t m_outstandingCount = 0;
	std::size_t m_outstandingBytes = 0;
	std::atomic_bool m_bIncomplete{false};
	std::future<void> m_writer;
};
