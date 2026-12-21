#pragma once

#include "Commands/RhiCommandRecordingLease.h"
#include "D3D12/Commands/D3D12RecordingUploadPage.h"

#include <array>
#include <cstdint>
#include <d3d12.h>
#include <memory>
#include <span>
#include <thread>
#include <vector>
#include <wrl/client.h>

class D3D12RenderCommandList;
class D3D12RenderHardwareInterface;
class D3D12Rhi;

class D3D12CommandRecordingContext final
{
public:
	static constexpr std::uint32_t MaximumContextsPerFrameQueue = 8;

	static constexpr std::uint64_t UploadPageCapacityInBytes = 256 * 1024;
	D3D12CommandRecordingContext(D3D12Rhi& rhi, D3D12RenderHardwareInterface& hardwareInterface, std::uint32_t maximumFramesInFlight) noexcept;
	~D3D12CommandRecordingContext() noexcept;

	D3D12CommandRecordingContext(const D3D12CommandRecordingContext&) = delete;
	D3D12CommandRecordingContext& operator=(const D3D12CommandRecordingContext&) = delete;
	D3D12CommandRecordingContext(D3D12CommandRecordingContext&&) = delete;
	D3D12CommandRecordingContext& operator=(D3D12CommandRecordingContext&&) = delete;

	void BeginFrame(std::uint32_t frameIndex) noexcept;
	RhiCommandRecordingLease Acquire(ERhiQueueType queueType, std::uint32_t frameIndex, RhiCommandRecordingOwner owner) noexcept;
	RhiSubmissionToken SubmitBatch(std::span<RhiCommandRecordingLease> leases, std::span<const RhiSubmissionToken> waitTokens = {}) noexcept;

private:
	enum class SlotState : std::uint8_t
	{
		Available,
		Recording,
		Closed,
		Submitted,
	};

	struct CommandSlot final
	{
		D3D12CommandRecordingContext* Owner = nullptr;
		Microsoft::WRL::ComPtr<ID3D12CommandAllocator> Allocator;
		Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList7> NativeCommandList;
		std::unique_ptr<D3D12RenderCommandList> CommandList;
		D3D12RecordingUploadPage UploadPage;
		std::thread::id RecordingThread;
		std::uint32_t FrameSlot = 0;
		std::uint32_t ContextIndex = 0;
		ERhiQueueType QueueType = ERhiQueueType::Graphics;
		SlotState State = SlotState::Available;
	};

	struct QueueFrameState final
	{
		std::array<CommandSlot, MaximumContextsPerFrameQueue> Slots;
		RhiSubmissionToken RetirementToken;
	};

	QueueFrameState& GetQueueFrameState(ERhiQueueType queueType, std::uint32_t frameIndex) noexcept;
	CommandSlot& AcquireSlot(ERhiQueueType queueType, std::uint32_t frameIndex) noexcept;
	void InitializeSlots();
	void InitializeSlot(CommandSlot& slot, ERhiQueueType queueType, std::uint32_t frameIndex, std::uint32_t contextIndex);
	void CreateNativeCommandObjects(CommandSlot& slot);
	void InitializeUploadPage(CommandSlot& slot);
	void NameSlotObjects(CommandSlot& slot) const noexcept;
	void ResetSlot(CommandSlot& slot) noexcept;
	void BeginSlot(CommandSlot& slot) noexcept;
	void CloseSlot(CommandSlot& slot) noexcept;
	void ReleaseSlot(CommandSlot& slot) noexcept;

	static void BeginLease(void* state) noexcept;
	static void CloseLease(void* state) noexcept;
	static void ReleaseLease(void* state) noexcept;
	static const wchar_t* QueueTypeName(ERhiQueueType queueType) noexcept;
	[[noreturn]] static void FailClose(const CommandSlot& slot, HRESULT result) noexcept;
	[[noreturn]] static void FailExhausted(ERhiQueueType queueType, std::uint32_t frameIndex) noexcept;

	D3D12Rhi* m_rhi = nullptr;
	D3D12RenderHardwareInterface* m_hardwareInterface = nullptr;
	std::vector<std::array<QueueFrameState, RhiQueueTypeCount>> m_frames;
};
