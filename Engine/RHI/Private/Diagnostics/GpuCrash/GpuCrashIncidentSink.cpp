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
		m_writer = std::thread([this] { RunWriter(); });
	}
	catch (...)
	{
		RemoveUnusedSlot();
		throw;
	}
}

GpuCrashIncidentSink::~GpuCrashIncidentSink()
{
	Finalize(false, false, 0);
	m_writer.join();
}

void GpuCrashIncidentSink::Enqueue(RhiGpuCrashArtifactId id, std::span<const std::byte> bytes) noexcept
{
	bool bReserved = false;
	try
	{
		{
			std::lock_guard lock(m_mutex);
			const bool bWriterUnavailable = m_bFinalizing || m_bWriteFailed.load(std::memory_order_relaxed);
			const bool bPayloadRejected = bWriterUnavailable || bytes.empty();
			const bool bQueueFull = m_outstandingCount == MaximumPayloads || bytes.size() > MaximumQueuedBytes - m_outstandingBytes;

			if (bPayloadRejected || bQueueFull)
			{
				MarkIncomplete();
				return;
			}

			++m_outstandingCount;
			m_outstandingBytes += bytes.size();
			bReserved = true;
		}

		Payload payload;
		payload.Id = id;
		payload.Bytes.assign(bytes.begin(), bytes.end());

		{
			std::lock_guard lock(m_mutex);
			m_queue[(m_head + m_count) % MaximumPayloads] = std::move(payload);
			++m_count;
			bReserved = false;
		}

		m_workChanged.notify_all();
	}
	catch (...)
	{
		if (bReserved)
		{
			std::lock_guard lock(m_mutex);
			--m_outstandingCount;
			m_outstandingBytes -= bytes.size();
		}
		MarkIncomplete();
	}
}

void GpuCrashIncidentSink::MarkIncomplete() noexcept
{
	m_bIncomplete.store(true, std::memory_order_relaxed);
}

void GpuCrashIncidentSink::BeginCollection(std::int64_t nativeFailure) noexcept
{
	{
		std::lock_guard lock(m_mutex);
		m_nativeFailure = nativeFailure;
		m_bPublishCollection = true;
	}

	m_workChanged.notify_all();
}

void GpuCrashIncidentSink::Finalize(bool bSdkFinished, bool bTimedOut, std::int64_t nativeFailure) noexcept
{
	{
		std::lock_guard lock(m_mutex);
		if (m_bFinalizing)
		{
			return;
		}
		m_bFinalizing = true;
		m_bSdkFinished = bSdkFinished;
		m_bTimedOut = bTimedOut;
		m_nativeFailure = nativeFailure;
	}

	m_workChanged.notify_all();
}

bool GpuCrashIncidentSink::WaitUntilSettled(std::chrono::steady_clock::time_point deadline) noexcept
{
	std::unique_lock lock(m_mutex);
	return m_workChanged.wait_until(lock, deadline, [this] { return m_bSettled; });
}

void GpuCrashIncidentSink::RunWriter() noexcept
{
	for (;;)
	{
		Payload payload;
		bool bPublishCollection;
		{
			std::unique_lock lock(m_mutex);
			m_workChanged.wait(lock, [this] { return m_count != 0 || m_bPublishCollection || m_bFinalizing; });
			bPublishCollection = std::exchange(m_bPublishCollection, false);
			if (!bPublishCollection)
			{
				if (m_count == 0)
				{
					break;
				}
				payload = std::move(m_queue[m_head]);
				m_head = (m_head + 1) % MaximumPayloads;
				--m_count;
			}
		}

		try
		{
			if (bPublishCollection)
			{
				WriteManifest("Collecting");
			}
			else if (!m_bWriteFailed.load(std::memory_order_relaxed))
			{
				WritePayload(payload);
			}
		}
		catch (...)
		{
			MarkIncomplete();
			if (!bPublishCollection)
			{
				m_bWriteFailed.store(true, std::memory_order_relaxed);
			}
		}

		if (!bPublishCollection)
		{
			const std::size_t size = payload.Bytes.size();
			std::vector<std::byte>{}.swap(payload.Bytes);
			std::lock_guard lock(m_mutex);
			--m_outstandingCount;
			m_outstandingBytes -= size;
		}
	}

	PublishFinalIncident();

	{
		std::lock_guard lock(m_mutex);
		m_bSettled = true;
	}

	m_workChanged.notify_all();
}
