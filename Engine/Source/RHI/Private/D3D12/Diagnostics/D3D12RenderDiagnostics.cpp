#include "PCH.h"
#include "D3D12/Diagnostics/D3D12Verify.h"
#include "D3D12/Diagnostics/D3D12RenderDiagnostics.h"

#include "RHI/Public/Commands/RenderCommandList.h"
#include "Diagnostics/RhiTimestampQueryAllocator.h"

#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/D3DX12Includes.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "RHI/Public/Interop/RhiInteropService.h"

#include "Core/Public/Strings/StringUtils.h"

#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12RenderDiagnosticsLogger, "RHI.D3D12.Diagnostics");

class D3D12RenderDiagnostics final : public RenderDiagnostics
{
public:
	D3D12RenderDiagnostics(D3D12Rhi& rhi, std::uint32_t maximumFramesInFlight) noexcept :
		m_rhi(rhi),
		m_maximumFramesInFlight(maximumFramesInFlight),
		m_poolStates(static_cast<std::size_t>(maximumFramesInFlight) * RhiQueueTypeCount),
		m_queryAllocator(maximumFramesInFlight * static_cast<std::uint32_t>(RhiQueueTypeCount), kQueriesPerQueuePerFrame)
	{
		Initialize();
	}

	bool SupportsTimestampQueries() const noexcept override { return !m_poolStates.empty() && m_poolStates.front().TimestampFrequencyHz != 0; }

	RhiTimestampQueryHandle AllocateTimestampQuery(ERhiQueueType queueType) override
	{
		if (!IsRhiQueueTypeValid(queueType))
		{
			Diagnostics::Fatal(g_d3d12RenderDiagnosticsLogger, __FILE__, __LINE__, "Timestamp query requested for an invalid D3D12 queue.");
		}

		const std::uint32_t frameIndex = m_rhi.GetCurrentFrameIndex();
		if (frameIndex >= m_maximumFramesInFlight)
		{
			Diagnostics::Fatal(g_d3d12RenderDiagnosticsLogger, __FILE__, __LINE__, "D3D12 timestamp query addressed an invalid frame slot.");
		}

		const std::uint32_t poolIndex = GetPoolIndex(frameIndex, queueType);
		const RhiTimestampQueryHandle query = m_queryAllocator.Allocate(poolIndex);
		const RhiTimestampQueryLocation location = m_queryAllocator.Resolve(query);
		m_poolStates[location.PoolIndex].MappedReadback[location.QueryIndex] = 0;
		return query;
	}

	void ReleaseTimestampQuery(RhiTimestampQueryHandle query) noexcept override
	{
		const RhiTimestampQueryLocation location = m_queryAllocator.Resolve(query);
		m_poolStates[location.PoolIndex].MappedReadback[location.QueryIndex] = 0;
		m_queryAllocator.Release(query);
	}

	void WriteTimestamp(RenderCommandList& commandList, RhiTimestampQueryHandle query) noexcept override
	{
		const RhiTimestampQueryLocation location = m_queryAllocator.Resolve(query);
		PoolTimingState& poolState = m_poolStates[location.PoolIndex];
		if (commandList.GetQueueType() != poolState.QueueType)
		{
			Diagnostics::Fatal(g_d3d12RenderDiagnosticsLogger, __FILE__, __LINE__, "D3D12 timestamp query was written on a different queue than it was allocated for.");
		}

		const RhiNativeInteropRequest request{.Consumer = ERhiNativeInteropConsumer::Diagnostics, .Reason = "Write D3D12 timestamp query"};
		const NativeGraphicsCommandListHandle nativeHandle = commandList.GetNativeHandle(request);
		auto* const nativeCommandList = static_cast<ID3D12GraphicsCommandList*>(nativeHandle.Value);

		if (nativeCommandList == nullptr)
		{
			Diagnostics::Fatal(g_d3d12RenderDiagnosticsLogger, __FILE__, __LINE__, "D3D12 timestamp query has no native command list.");
		}

		nativeCommandList->EndQuery(poolState.QueryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, location.QueryIndex);

		nativeCommandList->ResolveQueryData(
			poolState.QueryHeap.Get(),
			D3D12_QUERY_TYPE_TIMESTAMP,
			location.QueryIndex,
			1,
			poolState.ReadbackAllocation->Resource.Get(),
			static_cast<UINT64>(location.QueryIndex) * sizeof(std::uint64_t));
	}

	bool TryResolveTimestamp(RhiTimestampQueryHandle query, std::uint64_t& outTicks) const noexcept override
	{
		const RhiTimestampQueryLocation location = m_queryAllocator.Resolve(query);
		outTicks = m_poolStates[location.PoolIndex].MappedReadback[location.QueryIndex];
		return true;
	}

	double GetTimestampPeriodNanoseconds(RhiTimestampQueryHandle query) const noexcept override
	{
		const RhiTimestampQueryLocation location = m_queryAllocator.Resolve(query);
		return 1'000'000'000.0 / static_cast<double>(m_poolStates[location.PoolIndex].TimestampFrequencyHz);
	}

	std::uint32_t GetTimestampValidBits(RhiTimestampQueryHandle) const noexcept override { return 64; }

private:
	static constexpr std::uint32_t kQueriesPerQueuePerFrame = 4096;

	struct PoolTimingState
	{
		Microsoft::WRL::ComPtr<ID3D12QueryHeap> QueryHeap;
		std::unique_ptr<D3D12GpuAllocationRecord> ReadbackAllocation;
		std::uint64_t* MappedReadback = nullptr;
		std::uint64_t TimestampFrequencyHz = 0;
		ERhiQueueType QueueType = ERhiQueueType::Graphics;
	};

	static std::uint32_t GetPoolIndex(std::uint32_t frameIndex, ERhiQueueType queueType) noexcept
	{
		return frameIndex * static_cast<std::uint32_t>(RhiQueueTypeCount) + static_cast<std::uint32_t>(RhiQueueTypeToIndex(queueType));
	}

	void Initialize() noexcept
	{
		if (m_rhi.GetDevice() == nullptr)
		{
			Diagnostics::Fatal(g_d3d12RenderDiagnosticsLogger, __FILE__, __LINE__, "Cannot initialize D3D12 timing without a device.");
		}

		for (std::uint32_t frameIndex = 0; frameIndex < m_maximumFramesInFlight; ++frameIndex)
		{
			for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
			{
				InitializePoolState(frameIndex, static_cast<ERhiQueueType>(queueIndex));
			}
		}
	}

	void InitializePoolState(std::uint32_t frameIndex, ERhiQueueType queueType) noexcept
	{
		PoolTimingState& poolState = m_poolStates[GetPoolIndex(frameIndex, queueType)];
		poolState.QueueType = queueType;
		const HRESULT timestampStatus = m_rhi.GetCommandQueue(queueType)->GetTimestampFrequency(&poolState.TimestampFrequencyHz);

		if (FAILED(timestampStatus) || poolState.TimestampFrequencyHz == 0)
		{
			Diagnostics::Fatal(g_d3d12RenderDiagnosticsLogger, __FILE__, __LINE__, "D3D12 command queue does not expose a timestamp frequency.");
		}

		const D3D12_QUERY_HEAP_DESC queryHeapDesc{
			.Type = queueType == ERhiQueueType::Copy ? D3D12_QUERY_HEAP_TYPE_COPY_QUEUE_TIMESTAMP : D3D12_QUERY_HEAP_TYPE_TIMESTAMP,
			.Count = kQueriesPerQueuePerFrame,
			.NodeMask = 0
		};

		CHECK_D3D12(m_rhi.GetDevice()->CreateQueryHeap(&queryHeapDesc, IID_PPV_ARGS(poolState.QueryHeap.ReleaseAndGetAddressOf())));

		const auto readbackDesc = CD3DX12_RESOURCE_DESC::Buffer(kQueriesPerQueuePerFrame * sizeof(std::uint64_t));
		const std::wstring queueName = Strings::ToWide(RhiQueueTypeToString(queueType));
		const std::wstring readbackName = std::wstring(L"D3D12TimestampReadback_") + queueName + L"_Frame" + std::to_wstring(frameIndex);

		auto readbackAllocation = m_rhi.GetMemoryAllocator().CreateResource(readbackDesc, D3D12_RESOURCE_STATE_COPY_DEST, RhiMemoryResidencyClass::HostReadback, readbackName);
		if (readbackAllocation == nullptr)
		{
			Diagnostics::Fatal(g_d3d12RenderDiagnosticsLogger, __FILE__, __LINE__, "Failed to allocate a D3D12 timestamp readback buffer.");
		}

		if (FAILED(readbackAllocation->Resource->Map(0, nullptr, reinterpret_cast<void**>(&poolState.MappedReadback))))
		{
			Diagnostics::Fatal(g_d3d12RenderDiagnosticsLogger, __FILE__, __LINE__, "Failed to map a D3D12 timestamp readback buffer.");
		}
		readbackAllocation->CpuMappedAddress = poolState.MappedReadback;

		std::memset(poolState.MappedReadback, 0, static_cast<std::size_t>(readbackDesc.Width));
		poolState.ReadbackAllocation = std::move(readbackAllocation);
		const std::wstring queryHeapName = std::wstring(L"D3D12TimestampQueryHeap_") + queueName + L"_Frame" + std::to_wstring(frameIndex);
		poolState.QueryHeap->SetName(queryHeapName.c_str());
	}

	D3D12Rhi& m_rhi;
	std::uint32_t m_maximumFramesInFlight = 0;
	std::vector<PoolTimingState> m_poolStates;
	RhiTimestampQueryAllocator m_queryAllocator;
};

std::unique_ptr<RenderDiagnostics> CreateD3D12RenderDiagnostics(D3D12Rhi& rhi, std::uint32_t maximumFramesInFlight)
{
	return std::make_unique<D3D12RenderDiagnostics>(rhi, maximumFramesInFlight);
}
