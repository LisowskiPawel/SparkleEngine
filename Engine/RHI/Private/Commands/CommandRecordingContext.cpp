#include "Commands/CommandRecordingContext.h"

#include "Core/Public/Diagnostics/Verify.h"

#include <algorithm>
#include <cassert>
#include <format>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_commandRecordingLogger, "RHI.Commands");

CommandRecordingSlot::CommandRecordingSlot(std::size_t ordinal) noexcept :
    m_frameSlot(static_cast<std::uint32_t>(ordinal / CommandRecordingContext::SlotsPerFrame)),
    m_contextIndex(static_cast<std::uint32_t>(ordinal % CommandRecordingContext::SlotsPerFrameQueue)),
    m_queueType(static_cast<ERhiQueueType>(ordinal % CommandRecordingContext::SlotsPerFrame / CommandRecordingContext::SlotsPerFrameQueue))
{
}

CommandRecordingSlot::~CommandRecordingSlot() noexcept = default;

RenderCommandList& CommandRecordingSlot::BeginRecording() noexcept
{
	if (m_status != Status::Recording)
	{
		Fail("begin outside its recording lease");
	}

	const std::thread::id thread = std::this_thread::get_id();
	if (m_recordingThread != thread)
	{
		if (m_recordingThread != std::thread::id{})
		{
			Fail("record from a second thread");
		}
		BeginNative();
		m_recordingThread = thread;
	}
	return *m_commandList;
}

void CommandRecordingSlot::Close() noexcept
{
	if (m_status == Status::Closed)
	{
		return;
	}
	(void) BeginRecording();
	CloseNative();
	m_status = Status::Closed;
}

void CommandRecordingSlot::Release() noexcept
{
	// The native list never executed, so its memory is reusable without a queue token.
	if (m_recordingThread != std::thread::id{})
	{
		Close();
	}
	Reset();
}

void CommandRecordingSlot::Reset() noexcept
{
	if (m_recordingThread != std::thread::id{})
	{
		m_commandList->ResetTrackedResources();
		m_commandList->ResetBoundState();
		ResetNative();
	}
	m_recordingThread = {};
	m_status = Status::Available;
}

std::string CommandRecordingSlot::MakeDebugName(std::string_view object) const
{
	return std::format("Sparkle {} {} Frame {} Context {}", RhiQueueTypeToString(m_queueType), object, m_frameSlot, m_contextIndex);
}

[[noreturn]] void CommandRecordingSlot::Fail(std::string_view operation) const noexcept
{
	Diagnostics::Fatal(g_commandRecordingLogger, __FILE__, __LINE__, std::format("{} cannot {}.", MakeDebugName("Command List"), operation));
}

CommandRecordingContext::CommandRecordingContext(std::uint32_t maximumFramesInFlight) :
    m_frameRetirements(maximumFramesInFlight)
{
	m_slots.reserve(maximumFramesInFlight * SlotsPerFrame);
}

CommandRecordingContext::~CommandRecordingContext() noexcept = default;

void CommandRecordingContext::BeginFrame(std::uint32_t frameIndex) noexcept
{
	m_owner.AssertAccess();
	const auto frameSlot = frameIndex % m_frameRetirements.size();
	WaitForFrame(m_frameRetirements[frameSlot]);
	for (const auto& slot : std::span(m_slots).subspan(frameSlot * SlotsPerFrame, SlotsPerFrame))
	{
		if (slot->m_status == CommandRecordingSlot::Status::Submitted)
		{
			slot->Reset();
		}
		else if (slot->m_status != CommandRecordingSlot::Status::Available)
		{
			slot->Fail("begin a frame while its recording lease is active");
		}
	}
}

RhiCommandRecordingLease CommandRecordingContext::Acquire(ERhiQueueType queueType, std::uint32_t frameIndex, RhiCommandRecordingOwner owner) noexcept
{
	m_owner.AssertAccess();
	const auto offset = frameIndex % m_frameRetirements.size() * SlotsPerFrame + RhiQueueTypeToIndex(queueType) * SlotsPerFrameQueue;
	const auto slots = std::span(m_slots).subspan(offset, SlotsPerFrameQueue);
	const auto available = std::ranges::find_if(slots, [](const auto& slot) { return slot->m_status == CommandRecordingSlot::Status::Available; });
	if (available == slots.end())
	{
		slots.back()->Fail("be acquired because every recording context is in use");
	}

	CommandRecordingSlot& slot = **available;
	slot.m_status = CommandRecordingSlot::Status::Recording;
	slot.m_commandList->m_recordingOwner = owner;
	return RhiCommandRecordingLease(slot);
}

std::optional<ERhiQueueType> CommandRecordingContext::AdmitBatch(std::span<const RhiCommandRecordingLease> leases) const noexcept
{
	if (leases.empty() || leases.size() > SlotsPerFrameQueue)
	{
		return std::nullopt;
	}

	const auto* const first = leases.front().m_slot;
	const auto matches = [this, first](const RhiCommandRecordingLease& lease)
	{
		const bool bOwned = std::ranges::any_of(m_slots, [&lease](const auto& slot) { return slot.get() == lease.m_slot; });
		return bOwned && lease.m_slot->m_queueType == first->m_queueType;
	};
	return std::ranges::all_of(leases, matches) ? std::optional{first->m_queueType} : std::nullopt;
}

CommandRecordingContext::SlotBatch CommandRecordingContext::CloseBatch(std::span<RhiCommandRecordingLease> leases) noexcept
{
	m_owner.AssertAccess();
	SlotBatch slots{};
	for (std::size_t index = 0; index < leases.size(); ++index)
	{
		leases[index].Close();
		slots[index] = std::exchange(leases[index].m_slot, nullptr);
	}
	return slots;
}

void CommandRecordingContext::CompleteBatch(std::span<CommandRecordingSlot* const> slots, RhiSubmissionToken token) noexcept
{
	for (CommandRecordingSlot* const slot : slots)
	{
		assert(!token.IsValid() || token.Queue == slot->m_queueType);
		slot->m_commandList->ResolveTrackedResources(token);
		slot->m_status = CommandRecordingSlot::Status::Submitted;
		m_frameRetirements[slot->m_frameSlot].MarkUsed(token);
	}
}

void CommandRecordingContext::WaitForFrame(RhiSubmissionState& frame) noexcept
{
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const RhiSubmissionToken token = frame.GetToken(static_cast<ERhiQueueType>(queueIndex));
		if (token.IsValid())
		{
			WaitForSubmission(token);
		}
	}
	frame.Clear();
}

void CommandRecordingContext::DestroySlots() noexcept
{
	m_owner.AssertAccess();
	for (RhiSubmissionState& frame : m_frameRetirements)
	{
		WaitForFrame(frame);
	}
	m_slots.clear();
}
