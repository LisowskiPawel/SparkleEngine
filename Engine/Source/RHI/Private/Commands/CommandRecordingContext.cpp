// The reusable command lists of every frame in flight, from the lease of a recording to the retirement of its submission.

#include "Commands/CommandRecordingContext.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_commandRecordingLogger, "RHI.Commands");

CommandRecordingSlot::CommandRecordingSlot(std::size_t ordinal, GpuMemoryAllocator& memoryAllocator, std::uint64_t constantBufferAlignment) :
	m_frameSlot(static_cast<std::uint32_t>(ordinal / CommandRecordingContext::SlotsPerFrame)),
	m_contextIndex(static_cast<std::uint32_t>(ordinal % RhiRecordingLeasesPerFrameQueue)),
	m_queueType(static_cast<RhiQueueType>(ordinal % CommandRecordingContext::SlotsPerFrame / RhiRecordingLeasesPerFrameQueue)),
	m_uploads(memoryAllocator, constantBufferAlignment, MakeWideDebugName("Recording Upload"))
{
}

CommandRecordingSlot::~CommandRecordingSlot() noexcept = default;

RhiCommandList& CommandRecordingSlot::BeginRecording() noexcept
{
	const bool bNotRecording = m_status != CommandRecordingStatus::Recording;
	if (bNotRecording)
	{
		Fail("begin outside its recording lease");
	}

	const std::thread::id thread = std::this_thread::get_id();
	const bool bRecordingThreadDiffers = m_recordingThread != thread;
	if (bRecordingThreadDiffers)
	{
		const bool bNotId = m_recordingThread != std::thread::id{};
		if (bNotId)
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
	const bool bIsClosed = m_status == CommandRecordingStatus::Closed;
	if (bIsClosed)
	{
		return;
	}

	BeginRecording();
	CloseNative();
	m_status = CommandRecordingStatus::Closed;
}

void CommandRecordingSlot::Release() noexcept
{
	// The native list never executed, so its memory is reusable without a queue token.
	const bool bNotId = m_recordingThread != std::thread::id{};
	if (bNotId)
	{
		Close();
	}

	Reset();
}

void CommandRecordingSlot::Reset() noexcept
{
	const bool bNotId = m_recordingThread != std::thread::id{};
	if (bNotId)
	{
		m_commandList->ResetTrackedResources();
		m_commandList->ResetBoundState();
		m_uploads.Reset();
		ResetNative();
	}

	m_recordingThread = {};
	m_status = CommandRecordingStatus::Available;
}

std::string CommandRecordingSlot::MakeDebugName(std::string_view object) const
{
	const auto queueName = RhiQueueTypeToString(m_queueType);
	auto debugName = std::format("Sparkle {} {} Frame {} Context {}", queueName, object, m_frameSlot, m_contextIndex);
	return debugName;
}

std::wstring CommandRecordingSlot::MakeWideDebugName(std::string_view object) const
{
	const std::string name = MakeDebugName(object);
	auto wideDebugName = Strings::ToWide(name);
	return wideDebugName;
}

[[noreturn]] void CommandRecordingSlot::Fail(std::string_view operation) const noexcept
{
	const auto debugName = MakeDebugName("Command List");
	const std::string message = std::format("{} cannot {}.", debugName, operation);
	Diagnostics::Fatal(g_commandRecordingLogger, __FILE__, __LINE__, message);
}

CommandRecordingContext::CommandRecordingContext(const CommandQueues& queues, std::uint32_t maximumFramesInFlight) :
	m_queues(queues),
	m_frameRetirements(maximumFramesInFlight)
{
	m_slots.reserve(maximumFramesInFlight * SlotsPerFrame);
}

CommandRecordingContext::~CommandRecordingContext() noexcept
{
	m_owner.AssertAccess();

	for (RhiSubmissionState& frame : m_frameRetirements)
	{
		WaitForFrame(frame);
	}
}

void CommandRecordingContext::BeginFrame(std::uint32_t frameIndex) noexcept
{
	m_owner.AssertAccess();
	const auto frameSlot = frameIndex % m_frameRetirements.size();
	WaitForFrame(m_frameRetirements[frameSlot]);

	for (const auto& slot : std::span(m_slots).subspan(frameSlot * SlotsPerFrame, SlotsPerFrame))
	{
		const bool bIsSubmitted = slot->m_status == CommandRecordingStatus::Submitted;
		if (bIsSubmitted)
		{
			slot->Reset();
		}
		else
		{
			const bool bNotAvailable = slot->m_status != CommandRecordingStatus::Available;
			if (bNotAvailable)
			{
				slot->Fail("begin a frame while its recording lease is active");
			}
		}
	}
}

RhiCommandRecordingLease CommandRecordingContext::Acquire(RhiQueueType queueType, std::uint32_t frameIndex, RhiCommandRecordingOwner owner) noexcept
{
	m_owner.AssertAccess();
	const auto offset = frameIndex % m_frameRetirements.size() * SlotsPerFrame + RhiQueueTypeToIndex(queueType) * RhiRecordingLeasesPerFrameQueue;
	const auto slots = std::span(m_slots).subspan(offset, RhiRecordingLeasesPerFrameQueue);
	const auto available = std::ranges::find_if(
		slots,
		[](const auto& slot)
		{
			const bool bMatches = slot->m_status == CommandRecordingStatus::Available;
			return bMatches;
		});
	const bool bMissingAvailable = available == slots.end();
	if (bMissingAvailable)
	{
		slots.back()->Fail("be acquired because every recording context is in use");
	}

	CommandRecordingSlot& slot = **available;
	slot.m_status = CommandRecordingStatus::Recording;
	slot.m_commandList->m_recordingOwner = owner;
	auto acquire = RhiCommandRecordingLease(slot);
	return acquire;
}

bool CommandRecordingContext::CanSubmit(std::span<const RhiCommandRecordingLease> leases) const noexcept
{
	const bool bInvalidLeaseCount = leases.empty() || leases.size() > RhiRecordingLeasesPerFrameQueue;
	if (bInvalidLeaseCount)
	{
		return false;
	}

	const auto* const first = leases.front().m_slot;
	const auto matches = [this, first](const RhiCommandRecordingLease& lease)
	{
		const bool bOwned = std::ranges::any_of(
			m_slots,
			[&lease](const auto& slot)
			{
				const bool bMatches = slot.get() == lease.m_slot;
				return bMatches;
			});
		const bool bMatches = bOwned && lease.m_slot->m_queueType == first->m_queueType;
		return bMatches;
	};

	const bool bSubmit = std::ranges::all_of(leases, matches);
	return bSubmit;
}

RhiSubmissionToken CommandRecordingContext::Submit(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits) noexcept
{
	m_owner.AssertAccess();
	RequireSubmitted(waits);

	const RhiQueueType queueType = leases.front().GetQueueType();
	std::array<NativeGraphicsCommandListHandle, RhiRecordingLeasesPerFrameQueue> commandLists{};
	for (std::size_t index = 0; index < leases.size(); ++index)
	{
		leases[index].Close();
		commandLists[index] = leases[index].m_slot->m_commandList->GetNativeHandle();
	}

	const auto closedLists = std::span(commandLists).first(leases.size());
	const RhiSubmissionToken token = m_queues[RhiQueueTypeToIndex(queueType)]->Submit(closedLists, waits);
	for (RhiCommandRecordingLease& lease : leases)
	{
		CommandRecordingSlot& slot = *std::exchange(lease.m_slot, nullptr);
		slot.m_commandList->ResolveTrackedResources(token);
		slot.m_status = CommandRecordingStatus::Submitted;
		m_frameRetirements[slot.m_frameSlot].MarkUsed(token);
	}

	return token;
}

void CommandRecordingContext::RequireSubmitted(const RhiSubmissionState& waits) const noexcept
{
	for (const CommandQueue* const producer : m_queues)
	{
		const auto queueType = producer->GetQueueType();
		const RhiSubmissionToken token = waits.GetToken(queueType);
		const bool bNotSubmitted = token.IsValid() && !producer->HasSubmitted(token.Value);
		if (bNotSubmitted)
		{
			Diagnostics::Fatal(g_commandRecordingLogger, __FILE__, __LINE__, "A submission waits for a queue value that was never submitted.");
		}
	}
}

void CommandRecordingContext::WaitForFrame(RhiSubmissionState& frame) noexcept
{
	for (CommandQueue* const queue : m_queues)
	{
		const auto queueType = queue->GetQueueType();
		const RhiSubmissionToken token = frame.GetToken(queueType);
		queue->WaitForSubmission(token.Value);
	}

	frame.Clear();
}
