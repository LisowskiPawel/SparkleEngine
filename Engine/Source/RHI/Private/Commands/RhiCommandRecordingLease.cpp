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
	if (m_slot != nullptr)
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
	if (this != &other)
	{
		if (m_slot != nullptr)
		{
			m_slot->Release();
		}
		m_slot = std::exchange(other.m_slot, nullptr);
	}
	return *this;
}

ERhiQueueType RhiCommandRecordingLease::GetQueueType() const noexcept
{
	assert(m_slot != nullptr);
	return m_slot->GetQueueType();
}

RenderCommandList& RhiCommandRecordingLease::GetCommandList() noexcept
{
	assert(m_slot != nullptr);
	return m_slot->BeginRecording();
}

void RhiCommandRecordingLease::Close() noexcept
{
	if (m_slot != nullptr)
	{
		m_slot->Close();
	}
}
