// Gives one thread exclusive use of a recording slot and returns the slot when the lease ends.

#include "RHI/Public/Commands/RhiCommandRecordingLease.h"

#include "Commands/CommandRecordingContext.h"

#include <cassert>
#include <utility>

RhiCommandRecordingLease::RhiCommandRecordingLease(CommandRecordingSlot& slot) noexcept :
	m_slot(&slot)
{
}

RhiCommandRecordingLease::~RhiCommandRecordingLease() noexcept
{
	const bool bHasSlot = m_slot != nullptr;
	if (bHasSlot)
	{
		m_slot->Release();
	}
}

RhiCommandRecordingLease::RhiCommandRecordingLease(RhiCommandRecordingLease&& other) noexcept :
	m_slot(std::exchange(other.m_slot, nullptr))
{
}

RhiCommandRecordingLease& RhiCommandRecordingLease::operator=(RhiCommandRecordingLease&& other) noexcept
{
	const bool bDifferentObject = this != &other;
	if (bDifferentObject)
	{
		const bool bHasSlot = m_slot != nullptr;
		if (bHasSlot)
		{
			m_slot->Release();
		}

		m_slot = std::exchange(other.m_slot, nullptr);
	}

	return *this;
}

RhiQueueType RhiCommandRecordingLease::GetQueueType() const noexcept
{
	assert(m_slot != nullptr);
	auto queueType = m_slot->GetQueueType();
	return queueType;
}

RhiCommandList& RhiCommandRecordingLease::GetCommandList() noexcept
{
	assert(m_slot != nullptr);
	auto& commandList = m_slot->BeginRecording();
	return commandList;
}

void RhiCommandRecordingLease::Close() noexcept
{
	const bool bHasSlot = m_slot != nullptr;
	if (bHasSlot)
	{
		m_slot->Close();
	}
}
