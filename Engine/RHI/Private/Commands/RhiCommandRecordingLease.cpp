#include "Commands/RhiCommandRecordingLease.h"
#include "Commands/RhiCommandRecordingLeaseAccess.h"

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

// The move-only lease is transferred field-wise and reset to prevent a second release.
// NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
RhiCommandRecordingLeaseBackendState RhiCommandRecordingLeaseAccess::Consume(RhiCommandRecordingLease&& lease) noexcept
{
	RhiCommandRecordingLeaseBackendState state{
		.State = lease.m_recording.BackendState,
		.CommandList = lease.m_recording.CommandList,
		.QueueType = lease.m_recording.QueueType,
		.FrameSlot = lease.m_recording.FrameSlot,
		.ContextIndex = lease.m_recording.ContextIndex,
		.Owner = lease.m_recording.Owner,
		.bClosed = lease.m_bClosed
	};
	lease.m_recording = {};
	lease.m_bClosed = false;
	return state;
}

bool RhiCommandRecordingLeaseAccess::Matches(const RhiCommandRecordingLeaseBackendState& state, const RhiCommandRecordingLeaseBackendState& expected) noexcept
{
	return state.State == expected.State && state.CommandList == expected.CommandList && state.QueueType == expected.QueueType && state.FrameSlot == expected.FrameSlot
		&& state.ContextIndex == expected.ContextIndex && state.Owner.PartitionIndex == expected.Owner.PartitionIndex && state.Owner.TaskIdentity == expected.Owner.TaskIdentity
		&& state.bClosed == expected.bClosed;
}
