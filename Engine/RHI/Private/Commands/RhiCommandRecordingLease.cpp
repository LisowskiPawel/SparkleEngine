#include "Commands/RhiCommandRecordingLease.h"
#include "Commands/RhiCommandRecordingLeaseAccess.h"

#include <algorithm>
#include <cassert>
#include <utility>

RhiCommandRecordingLease::RhiCommandRecordingLease() noexcept = default;

RhiCommandRecordingLease::~RhiCommandRecordingLease() noexcept
{
	Release();
}

RhiCommandRecordingLease::RhiCommandRecordingLease(RhiCommandRecordingLease&& other) noexcept :
	m_recording(std::exchange(other.m_recording, {})),
	m_bClosed(std::exchange(other.m_bClosed, false))
{
}

RhiCommandRecordingLease& RhiCommandRecordingLease::operator=(RhiCommandRecordingLease&& other) noexcept
{
	if (this != &other)
	{
		Release();
		m_recording = std::exchange(other.m_recording, {});
		m_bClosed = std::exchange(other.m_bClosed, false);
	}

	return *this;
}

RenderCommandList& RhiCommandRecordingLease::GetCommandList() noexcept
{
	assert(m_recording.CommandList != nullptr);
	assert(!m_bClosed);
	BeginRecording();
	return *m_recording.CommandList;
}

void RhiCommandRecordingLease::Close() noexcept
{
	if (m_recording.BackendState == nullptr || m_bClosed)
	{
		return;
	}

	BeginRecording();
	if (m_recording.Close != nullptr)
	{
		m_recording.Close(m_recording.BackendState);
	}
	m_bClosed = true;
}

void RhiCommandRecordingLease::Release() noexcept
{
	if (m_recording.BackendState != nullptr && m_recording.Release != nullptr)
	{
		m_recording.Release(m_recording.BackendState);
	}
}

void RhiCommandRecordingLease::BeginRecording() noexcept
{
	if (m_recording.Begin != nullptr)
	{
		m_recording.Begin(m_recording.BackendState);
	}
}

RhiCommandRecordingLease RhiCommandRecordingLeaseAccess::Create(const Initialization& initialization) noexcept
{
	RhiCommandRecordingLease lease;
	lease.m_recording = initialization;
	return lease;
}

std::optional<ERhiQueueType> RhiCommandRecordingLeaseAccess::AdmitBatch(
	std::span<const RhiCommandRecordingLease> leases,
	const void* recordingContext,
	std::size_t capacity) noexcept
{
	if (leases.empty() || leases.size() > capacity)
	{
		return std::nullopt;
	}

	const ERhiQueueType queue = leases.front().GetQueueType();
	const auto matches = [recordingContext, queue](const RhiCommandRecordingLease& lease)
	{
		const auto& recording = lease.m_recording;
		return lease.IsValid() && recording.RecordingContext == recordingContext && recording.QueueType == queue;
	};
	return std::ranges::all_of(leases, matches) ? std::optional{queue} : std::nullopt;
}

void* RhiCommandRecordingLeaseAccess::CloseAndTakeSlot(RhiCommandRecordingLease& lease) noexcept
{
	assert(lease.IsValid());
	lease.Close();
	void* const slot = lease.m_recording.BackendState;
	lease.m_recording = {};
	lease.m_bClosed = false;
	return slot;
}
