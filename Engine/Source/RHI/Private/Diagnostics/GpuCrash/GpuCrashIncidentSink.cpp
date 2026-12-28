// Collects everything known about one GPU crash and stores it as an incident.

#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashIncidentSink.h"

#include <utility>

GpuCrashIncidentSink::GpuCrashIncidentSink(const std::filesystem::path& outputRoot, std::string incidentId, nlohmann::json identity) :
	m_identity(std::move(incidentId)),
	m_candidate(std::move(identity))
{
	try
	{
		ReserveSlot(outputRoot);
		m_writer = std::async(std::launch::async, [this] { RunWriter(); });
	}
	catch (...)
	{
		RemoveUnusedSlot();
		throw;
	}
}

GpuCrashIncidentSink::~GpuCrashIncidentSink()
{
	if (m_writer.valid())
	{
		Finish(0, false, false, std::chrono::steady_clock::time_point::max());
	}
}

void GpuCrashIncidentSink::Enqueue(std::string name, std::span<const std::byte> bytes) noexcept
{
	constexpr auto maximumPayloads = 256;
	constexpr auto maximumBytes = 256u * 1024u * 1024u;
	{
		std::lock_guard lock(m_mutex);
		if (m_result)
		{
			return;
		}

		const bool bQueueFull = m_outstandingCount == maximumPayloads || bytes.size() > maximumBytes - m_outstandingBytes;
		if (bQueueFull || bytes.empty())
		{
			MarkIncomplete();
			return;
		}

		++m_outstandingCount;
		m_outstandingBytes += bytes.size();
	}

	try
	{
		// Copy callback-owned bytes while other callbacks can reserve their own space.
		Payload payload{std::move(name), {bytes.begin(), bytes.end()}};
		std::lock_guard lock(m_mutex);
		m_pending.push_back(std::move(payload));
	}
	catch (...)
	{
		std::lock_guard lock(m_mutex);
		--m_outstandingCount;
		m_outstandingBytes -= bytes.size();
		MarkIncomplete();
	}
	m_workChanged.notify_all();
}

bool GpuCrashIncidentSink::Finish(std::int64_t nativeFailure, bool bSdkFinished, bool bTimedOut, std::chrono::steady_clock::time_point deadline) noexcept
{
	{
		std::lock_guard lock(m_mutex);
		if (!m_result)
		{
			m_result = CollectionResult{nativeFailure, bSdkFinished, bTimedOut};
		}
	}
	m_workChanged.notify_all();
	return m_writer.wait_until(deadline) == std::future_status::ready;
}

void GpuCrashIncidentSink::RunWriter() noexcept
{
	std::unique_lock lock(m_mutex);
	while (true)
	{
		m_workChanged.wait(
			lock,
			[this]
			{
				const bool bFinished = m_result && m_outstandingCount == 0;
				return !m_pending.empty() || bFinished;
			});
		if (m_pending.empty())
		{
			break;
		}

		auto payload = std::move(m_pending.front());
		m_pending.pop_front();
		lock.unlock();
		WritePayload(payload);

		const auto size = payload.Bytes.size();
		std::vector<std::byte>{}.swap(payload.Bytes);
		lock.lock();
		--m_outstandingCount;
		m_outstandingBytes -= size;
	}

	const auto result = *m_result;
	lock.unlock();
	if (result.NativeFailure != 0 || m_fileCount != 0)
	{
		WriteManifest(result);
	}
	else
	{
		RemoveUnusedSlot();
	}
	m_candidate.clear();
}
