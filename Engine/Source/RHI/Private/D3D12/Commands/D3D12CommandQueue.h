// One D3D12 queue with the fence that numbers its submissions.

#pragma once

#include "Commands/CommandQueue.h"

#include <d3d12.h>
#include <wrl/client.h>

#include <cstdint>
#include <source_location>
#include <span>
#include <string_view>

using Microsoft::WRL::ComPtr;

class D3D12Device;

class D3D12CommandQueue final : public CommandQueue
{
public:
	// A null nativeQueue makes the queue create its own.
	D3D12CommandQueue(D3D12Device& device, RhiQueueType queueType, ComPtr<ID3D12CommandQueue> nativeQueue) noexcept;
	~D3D12CommandQueue() noexcept override;

	static D3D12_COMMAND_LIST_TYPE GetNativeCommandListType(RhiQueueType queueType) noexcept;

	void WaitForIdle() noexcept override;
	std::uint64_t GetCompletedSubmissionValue() const noexcept override;

	const ComPtr<ID3D12CommandQueue>& GetNativeQueue() const noexcept
	{
		AssertOwner();
		return m_queue;
	}

private:
	void WaitForNativeSubmission(std::uint64_t submissionValue) noexcept override;
	void SubmitNative(std::span<const NativeGraphicsCommandListHandle> commandLists, const RhiSubmissionState& waits, std::uint64_t submissionValue) noexcept override;
	void Signal(std::uint64_t submissionValue) noexcept;

	// A failure is first shown to the GPU crash session, then it is fatal.
	void RequireSuccess(HRESULT result, std::string_view operation, std::source_location caller = std::source_location::current()) const noexcept;

	D3D12Device& m_device;
	ComPtr<ID3D12CommandQueue> m_queue;
	ComPtr<ID3D12Fence1> m_fence;
	HANDLE m_fenceEvent = nullptr;
};
