// Creates the D3D12 command allocators and lists that the command recording context reuses.

#include "D3D12/Commands/D3D12CommandRecordingContext.h"

#include "D3D12/Commands/D3D12CommandList.h"
#include "D3D12/Commands/D3D12CommandQueue.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Diagnostics/D3D12Result.h"

#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12CommandRecordingLogger, "RHI.D3D12.Commands");

class D3D12CommandRecordingSlot final : public CommandRecordingSlot
{
public:
	D3D12CommandRecordingSlot(D3D12Device& device, GpuMemoryAllocator& memoryAllocator, const D3D12DescriptorAllocator& descriptorAllocator, std::size_t ordinal) :
		CommandRecordingSlot(ordinal, memoryAllocator, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT)
	{
		const auto queueType = GetQueueType();
		const D3D12_COMMAND_LIST_TYPE nativeType = D3D12CommandQueue::GetNativeCommandListType(queueType);
		const HRESULT allocatorResult = device.GetNativeDevice()->CreateCommandAllocator(nativeType, IID_PPV_ARGS(&m_allocator));
		D3D12Result::RequireSuccess(allocatorResult, "ID3D12Device::CreateCommandAllocator", g_d3d12CommandRecordingLogger);
		const HRESULT listResult = device.GetNativeDevice()->CreateCommandList1(0, nativeType, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&m_nativeList));
		D3D12Result::RequireSuccess(listResult, "ID3D12Device4::CreateCommandList1", g_d3d12CommandRecordingLogger);
		const std::wstring allocatorName = MakeWideDebugName("Command Allocator");
		const std::wstring commandListName = MakeWideDebugName("Command List");
		m_allocator->SetName(allocatorName.c_str());
		m_nativeList->SetName(commandListName.c_str());
		const auto nativeListHandle = m_nativeList.Get();
		m_commandList = std::make_unique<D3D12CommandList>(queueType, memoryAllocator, m_uploads, descriptorAllocator, nativeListHandle);
	}

	~D3D12CommandRecordingSlot() noexcept override
	{
		// The crash context inside the command list must go before the native list.
		m_commandList.reset();
	}

private:
	void BeginNative() noexcept override
	{
		const auto result = m_allocator->Reset();
		D3D12Result::RequireSuccess(result, "ID3D12CommandAllocator::Reset", g_d3d12CommandRecordingLogger);
		const auto allocatorHandle = m_allocator.Get();
		const auto resetResult = m_nativeList->Reset(allocatorHandle, nullptr);
		D3D12Result::RequireSuccess(resetResult, "ID3D12GraphicsCommandList::Reset", g_d3d12CommandRecordingLogger);

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		static_cast<D3D12CommandList&>(*m_commandList).BeginDiagnosticRecording();
#endif
	}

	void CloseNative() noexcept override
	{
		const HRESULT result = m_nativeList->Close();
		const bool bResultFailed = FAILED(result);
		if (bResultFailed)
		{
			const std::string message = std::format("close (HRESULT=0x{:08X})", static_cast<std::uint32_t>(result));
			Fail(message);
		}
	}

	// The allocator can only be reset once its list has finished, which BeginNative relies on.
	void ResetNative() noexcept override {}

	ComPtr<ID3D12CommandAllocator> m_allocator;
	ComPtr<ID3D12GraphicsCommandList7> m_nativeList;
};

D3D12CommandRecordingContext::D3D12CommandRecordingContext(
	D3D12Device& device,
	GpuMemoryAllocator& memoryAllocator,
	const D3D12DescriptorAllocator& descriptorAllocator,
	std::uint32_t maximumFramesInFlight) noexcept :
	CommandRecordingContext(device.GetCommandQueues(), maximumFramesInFlight)
{
	for (std::size_t ordinal = 0; ordinal < maximumFramesInFlight * SlotsPerFrame; ++ordinal)
	{
		auto slot = std::make_unique<D3D12CommandRecordingSlot>(device, memoryAllocator, descriptorAllocator, ordinal);
		m_slots.push_back(std::move(slot));
	}
}
