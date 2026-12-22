#include "PCH.h"
#include "D3D12/Diagnostics/D3D12Verify.h"

#include "D3D12/Commands/D3D12CommandRecordingContext.h"

#include "Commands/RhiCommandRecordingLeaseAccess.h"
#include "D3D12/Commands/D3D12CommandQueue.h"
#include "D3D12/Commands/D3D12RenderCommandList.h"
#include "D3D12/D3D12RenderHardwareInterface.h"
#include "D3D12/Device/D3D12Rhi.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <exception>
#include <format>

D3D12CommandRecordingContext::D3D12CommandRecordingContext(D3D12Rhi& rhi, D3D12RenderHardwareInterface& hardwareInterface, std::uint32_t maximumFramesInFlight) noexcept :
	m_rhi(&rhi),
	m_hardwareInterface(&hardwareInterface),
	m_slots(static_cast<std::size_t>(maximumFramesInFlight) * CommandSlotsPerFrame),
	m_frameRetirements(maximumFramesInFlight)
{
	for (std::size_t index = 0; index < m_slots.size(); ++index)
	{
		auto& slot = m_slots[index];
		slot.AssignIdentity(index);
		InitializeSlot(slot);
	}
}

D3D12CommandRecordingContext::~D3D12CommandRecordingContext() noexcept
{
	for (const auto& frame : m_frameRetirements)
	{
		for (std::size_t queue = 0; queue < RhiQueueTypeCount; ++queue)
		{
			m_rhi->WaitForSubmission(frame.GetToken(static_cast<ERhiQueueType>(queue)));
		}
	}
}

void D3D12CommandRecordingContext::BeginFrame(std::uint32_t frameIndex) noexcept
{
	const auto frameSlot = frameIndex % m_frameRetirements.size();
	auto& frame = m_frameRetirements[frameSlot];
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const auto queue = static_cast<ERhiQueueType>(queueIndex);
		const auto slots = std::span(m_slots).subspan(CommandSlotQueueOffset(frameSlot, queue), CommandSlotsPerFrameQueue);
		m_rhi->WaitForSubmission(frame.GetToken(queue));

		for (CommandSlot& slot : slots)
		{
			ResetSlot(slot);
		}
	}
	frame.Clear();
}

RhiCommandRecordingLease D3D12CommandRecordingContext::Acquire(ERhiQueueType queueType, std::uint32_t frameIndex, RhiCommandRecordingOwner owner) noexcept
{
	const auto frameSlot = frameIndex % m_frameRetirements.size();
	const auto slots = std::span(m_slots).subspan(CommandSlotQueueOffset(frameSlot, queueType), CommandSlotsPerFrameQueue);
	const auto available = std::ranges::find(slots, SlotState::Available, &CommandRecordingSlot::State);
	if (available == slots.end())
	{
		FailExhausted(queueType, frameIndex);
	}
	CommandSlot& slot = *available;
	slot.CommandList->SetRecordingOwner(owner);
	slot.RecordingThread = {};
	slot.State = SlotState::Recording;

	return RhiCommandRecordingLeaseAccess::CreateForSlot<&D3D12CommandRecordingContext::BeginSlot, &D3D12CommandRecordingContext::CloseSlot, &D3D12CommandRecordingContext::ReleaseSlot>(slot);
}

RhiSubmissionToken D3D12CommandRecordingContext::SubmitBatch(std::span<RhiCommandRecordingLease> leases, std::span<const RhiSubmissionToken> waitTokens) noexcept
{
	const auto queue = RhiCommandRecordingLeaseAccess::AdmitBatch(leases, this, CommandSlotsPerFrameQueue);
	if (!queue)
	{
		return {};
	}

	std::array<CommandSlot*, CommandSlotsPerFrameQueue> slots{};
	std::array<ID3D12CommandList*, CommandSlotsPerFrameQueue> nativeCommandLists{};

	for (std::size_t index = 0; index < leases.size(); ++index)
	{
		auto* const slot = static_cast<CommandSlot*>(RhiCommandRecordingLeaseAccess::CloseAndTakeSlot(leases[index]));
		assert(slot->State == SlotState::Closed);

		slots[index] = slot;
		nativeCommandLists[index] = slot->NativeCommandList.Get();
	}

	const RhiSubmissionToken token = m_rhi->SubmitCommandLists(*queue, std::span<ID3D12CommandList* const>(nativeCommandLists.data(), leases.size()), waitTokens);

	for (auto* slot : std::span(slots).first(leases.size()))
	{
		slot->CompleteSubmission(*slot->CommandList, token, m_frameRetirements[slot->FrameSlot]);
	}
	return token;
}

void D3D12CommandRecordingContext::InitializeSlot(CommandSlot& slot)
{
	slot.Owner = this;

	CreateNativeCommandObjects(slot);
	InitializeUploadPage(slot);
	NameSlotObjects(slot);
}

void D3D12CommandRecordingContext::CreateNativeCommandObjects(CommandSlot& slot)
{
	const D3D12_COMMAND_LIST_TYPE nativeType = D3D12CommandQueue::GetNativeCommandListType(slot.QueueType);
	CHECK_D3D12(m_rhi->GetDevice()->CreateCommandAllocator(nativeType, IID_PPV_ARGS(slot.Allocator.ReleaseAndGetAddressOf())));
	CHECK_D3D12(m_rhi->GetDevice()->CreateCommandList(0, nativeType, slot.Allocator.Get(), nullptr, IID_PPV_ARGS(slot.NativeCommandList.ReleaseAndGetAddressOf())));
	slot.CommandList = std::make_unique<D3D12RenderCommandList>(*m_hardwareInterface, slot.NativeCommandList.Get(), slot.QueueType);
	CHECK_D3D12(slot.NativeCommandList->Close());
}

void D3D12CommandRecordingContext::InitializeUploadPage(CommandSlot& slot)
{
	const std::wstring uploadName = std::format(L"Sparkle {} Recording Upload Frame {} Context {}", QueueTypeName(slot.QueueType), slot.FrameSlot, slot.ContextIndex);
	slot.UploadPage.Initialize(*m_rhi, CommandRecordingUploadPageBytes, uploadName.c_str(), slot.RecordingThread);
	slot.CommandList->SetRecordingUploadPage(slot.UploadPage);
}

void D3D12CommandRecordingContext::NameSlotObjects(CommandSlot& slot) const noexcept
{
	const std::wstring allocatorName = std::format(L"Sparkle {} Command Allocator Frame {} Context {}", QueueTypeName(slot.QueueType), slot.FrameSlot, slot.ContextIndex);
	const std::wstring commandListName = std::format(L"Sparkle {} Command List Frame {} Context {}", QueueTypeName(slot.QueueType), slot.FrameSlot, slot.ContextIndex);
	(void) slot.Allocator->SetName(allocatorName.c_str());
	(void) slot.NativeCommandList->SetName(commandListName.c_str());
}

void D3D12CommandRecordingContext::ResetSlot(CommandSlot& slot) noexcept
{
	if (slot.State == SlotState::Recording || slot.State == SlotState::Closed)
	{
		SPARKLE_DEFINE_LOG_CATEGORY_STATIC(logger, "RHI.D3D12.Commands");
		const auto message = std::format("Cannot reuse frame {} context {} with an active {} recording lease.", slot.FrameSlot, slot.ContextIndex, RhiQueueTypeToString(slot.QueueType));
		Diagnostics::Fatal(logger, __FILE__, __LINE__, message);
	}
	slot.UploadPage.Reset();
	slot.RecordingThread = {};
	slot.State = SlotState::Available;
}

void D3D12CommandRecordingContext::BeginSlot(CommandSlot& slot) noexcept
{
	assert(slot.State == SlotState::Recording);

	const std::thread::id thread = std::this_thread::get_id();
	if (slot.RecordingThread == thread)
	{
		return;
	}

	assert(slot.RecordingThread == std::thread::id{});
	CHECK_D3D12(slot.Allocator->Reset());
	CHECK_D3D12(slot.NativeCommandList->Reset(slot.Allocator.Get(), nullptr));
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	slot.CommandList->BeginDiagnosticRecording();
	#endif

	slot.CommandList->ResetTrackedResources();
	slot.CommandList->ResetBoundState();
	slot.RecordingThread = thread;
}

void D3D12CommandRecordingContext::CloseSlot(CommandSlot& slot) noexcept
{
	assert(slot.State == SlotState::Recording);
	BeginSlot(slot);
	assert(slot.RecordingThread == std::this_thread::get_id());

	const HRESULT closeResult = slot.NativeCommandList->Close();
	if (FAILED(closeResult))
	{
		FailClose(slot, closeResult);
	}

	slot.RecordingThread = {};
	slot.State = SlotState::Closed;
}

void D3D12CommandRecordingContext::ReleaseSlot(CommandSlot& slot) noexcept
{
	if (slot.State == SlotState::Recording)
	{
		CloseSlot(slot);
	}

	if (slot.State == SlotState::Closed)
	{
		slot.CommandList->ResetTrackedResources();
		slot.State = SlotState::Available;
		ResetSlot(slot);
	}
}

const wchar_t* D3D12CommandRecordingContext::QueueTypeName(ERhiQueueType queueType) noexcept
{
	switch (queueType)
	{
		case ERhiQueueType::Graphics:
			return L"Graphics";
		case ERhiQueueType::Compute:
			return L"Compute";
		case ERhiQueueType::Copy:
			return L"Copy";
		case ERhiQueueType::Count:
		default:
			return L"Unknown";
	}
}

[[noreturn]] void D3D12CommandRecordingContext::FailClose(const CommandSlot& slot, HRESULT result) noexcept
{
	SPARKLE_DEFINE_LOG_CATEGORY_STATIC(logger, "RHI.D3D12.Commands");
	RhiDiagnosticMessage diagnosticMessage;
	while (slot.Owner->m_rhi->TryPopDebugMessage(diagnosticMessage))
	{
		SPDLOG_LOGGER_ERROR(logger, "D3D12 validation while closing {} command list: {}", RhiQueueTypeToString(slot.QueueType), diagnosticMessage.Text);
	}

	const auto failureMessage = std::format(
		"Failed to close {} command list for frame {} context {} (HRESULT=0x{:08X})",
		RhiQueueTypeToString(slot.QueueType),
		slot.FrameSlot,
		slot.ContextIndex,
		static_cast<std::uint32_t>(result));

	Diagnostics::Fatal(logger, __FILE__, __LINE__, failureMessage);

	std::terminate();
}

[[noreturn]] void D3D12CommandRecordingContext::FailExhausted(ERhiQueueType queueType, std::uint32_t frameIndex) noexcept
{
	SPARKLE_DEFINE_LOG_CATEGORY_STATIC(logger, "RHI.D3D12.Commands");

	const auto failureMessage = std::format("D3D12 command-recording contexts exhausted for {} queue frame {} (limit {}).", RhiQueueTypeToString(queueType), frameIndex, CommandSlotsPerFrameQueue);
	Diagnostics::Fatal(logger, __FILE__, __LINE__, failureMessage);

	std::terminate();
}
