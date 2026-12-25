#include "PCH.h"
#include "D3D12/Commands/D3D12CommandRecordingContext.h"

#include "Core/Public/Strings/StringUtils.h"
#include "D3D12/Commands/D3D12CommandQueue.h"
#include "D3D12/Commands/D3D12RecordingUploadAllocator.h"
#include "D3D12/Commands/D3D12CommandList.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Diagnostics/D3D12Verify.h"
#include "Diagnostics/RhiDiagnosticMessage.h"

#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12CommandRecordingLogger, "RHI.D3D12.Commands");

class D3D12CommandRecordingSlot final : public CommandRecordingSlot
{
public:
	D3D12CommandRecordingSlot(D3D12Device& device, D3D12DynamicRhi& hardwareInterface, std::size_t ordinal) :
		CommandRecordingSlot(ordinal),
		m_device(device),
		m_uploadPage(device.GetMemoryAllocator(), CommandRecordingUploadPageBytes, Strings::ToWide(MakeDebugName("Recording Upload")))
	{
		const D3D12_COMMAND_LIST_TYPE nativeType = D3D12CommandQueue::GetNativeCommandListType(GetQueueType());
		CHECK_D3D12(device.GetNativeDevice()->CreateCommandAllocator(nativeType, IID_PPV_ARGS(&m_allocator)));
		CHECK_D3D12(device.GetNativeDevice()->CreateCommandList1(0, nativeType, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&m_nativeList)));
		const std::wstring allocatorName = Strings::ToWide(MakeDebugName("Command Allocator"));
		const std::wstring commandListName = Strings::ToWide(MakeDebugName("Command List"));
		(void) m_allocator->SetName(allocatorName.c_str());
		(void) m_nativeList->SetName(commandListName.c_str());
		m_commandList = std::make_unique<D3D12CommandList>(hardwareInterface, m_uploadPage, m_nativeList.Get(), GetQueueType());
	}

	~D3D12CommandRecordingSlot() noexcept override
	{
		// The crash context inside the command list must go before the native list.
		m_commandList.reset();
	}

	ID3D12CommandList* GetNativeList() const noexcept { return m_nativeList.Get(); }

private:
	void BeginNative() noexcept override
	{
		CHECK_D3D12(m_allocator->Reset());
		CHECK_D3D12(m_nativeList->Reset(m_allocator.Get(), nullptr));
		#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		static_cast<D3D12CommandList&>(*m_commandList).BeginDiagnosticRecording();
		#endif
	}

	void CloseNative() noexcept override
	{
		const HRESULT result = m_nativeList->Close();
		if (SUCCEEDED(result))
		{
			return;
		}

		RhiDiagnosticMessage message;
		while (m_device.TryPopDebugMessage(message))
		{
			SPDLOG_LOGGER_ERROR(g_d3d12CommandRecordingLogger, "D3D12 validation while closing a command list: {}", message.Text);
		}
		Fail(std::format("close (HRESULT=0x{:08X})", static_cast<std::uint32_t>(result)));
	}

	void ResetNative() noexcept override { m_uploadPage.Reset(); }

	D3D12Device& m_device;
	D3D12RecordingUploadAllocator m_uploadPage;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_allocator;
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList7> m_nativeList;
};

D3D12CommandRecordingContext::D3D12CommandRecordingContext(D3D12Device& device, D3D12DynamicRhi& hardwareInterface, std::uint32_t maximumFramesInFlight) noexcept :
	CommandRecordingContext(maximumFramesInFlight),
	m_device(device)
{
	for (std::size_t ordinal = 0; ordinal < maximumFramesInFlight * SlotsPerFrame; ++ordinal)
	{
		m_slots.push_back(std::make_unique<D3D12CommandRecordingSlot>(device, hardwareInterface, ordinal));
	}
}

D3D12CommandRecordingContext::~D3D12CommandRecordingContext() noexcept
{
	DestroySlots();
}

void D3D12CommandRecordingContext::WaitForSubmission(RhiSubmissionToken token) noexcept
{
	m_device.WaitForSubmission(token);
}

RhiSubmissionToken D3D12CommandRecordingContext::SubmitBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits) noexcept
{
	const auto queue = AdmitBatch(leases);
	if (!queue)
	{
		return {};
	}

	const SlotBatch slots = CloseBatch(leases);
	std::array<ID3D12CommandList*, SlotsPerFrameQueue> nativeLists{};
	for (std::size_t index = 0; index < leases.size(); ++index)
	{
		nativeLists[index] = static_cast<const D3D12CommandRecordingSlot*>(slots[index])->GetNativeList();
	}

	const RhiSubmissionToken token = m_device.SubmitCommandLists(*queue, std::span(nativeLists).first(leases.size()), waits);
	CompleteBatch(std::span(slots).first(leases.size()), token);
	return token;
}
