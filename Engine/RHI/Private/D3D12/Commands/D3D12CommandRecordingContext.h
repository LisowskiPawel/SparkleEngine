#pragma once

#include "Commands/FrameCommandRecordingSlots.h"
#include "D3D12/Commands/D3D12RecordingUploadPage.h"

#include <cstdint>
#include <d3d12.h>
#include <memory>
#include <span>
#include <thread>
#include <wrl/client.h>

class D3D12RenderCommandList;
class D3D12RenderHardwareInterface;
class D3D12Rhi;

class D3D12CommandRecordingContext final
{
public:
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
	using SlotState = CommandRecordingSlot::Status;

	struct CommandSlot final : CommandRecordingSlot
	{
		D3D12CommandRecordingContext* Owner = nullptr;
		Microsoft::WRL::ComPtr<ID3D12CommandAllocator> Allocator;
		Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList7> NativeCommandList;
		std::unique_ptr<D3D12RenderCommandList> CommandList;
		D3D12RecordingUploadPage UploadPage;
		std::thread::id RecordingThread;
	};

	using SlotRing = FrameCommandRecordingSlots<CommandSlot>;
	void InitializeSlot(CommandSlot& slot);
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
	SlotRing m_slots;
};
