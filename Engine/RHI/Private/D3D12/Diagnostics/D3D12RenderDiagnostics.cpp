#include "PCH.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
#endif

#include "D3D12/Diagnostics/D3D12RenderDiagnostics.h"

#include "Commands/RenderCommandList.h"
#include "Diagnostics/RhiDiagnosticsComposition.h"

#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "Interop/RhiInteropService.h"

#include <D3D12MemAlloc.h>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

class D3D12RenderObjectDiagnostics final : public RenderObjectDiagnostics
{
public:
	void SetDebugName(const RenderCommandList& commandList, std::wstring_view debugName) noexcept override
	{
		SetD3D12ObjectDebugName(
			static_cast<ID3D12Object*>(
				commandList.GetNativeHandle(RhiNativeInteropRequest{.Consumer = ERhiNativeInteropConsumer::Diagnostics, .Reason = "Assign D3D12 command list debug name"}).Value),
			debugName);
	}

	void SetDebugName(RhiResourceHandle resource, std::wstring_view debugName) noexcept override
	{
		SetD3D12ObjectDebugName(static_cast<ID3D12Object*>(resource.Value), debugName);
		#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		D3D12GpuCrash::Resource(static_cast<ID3D12Resource*>(resource.Value));
		#endif
	}

	void SetDebugName(RhiOwnedMemoryBlockHandle memoryBlock, std::wstring_view debugName) noexcept override
	{
		D3D12GpuHeapRecord* const record = GetD3D12GpuHeapRecord(memoryBlock);
		if (record != nullptr)
		{
			record->DebugName = debugName;
			record->Allocation->SetName(record->DebugName.c_str());
		}
		SetD3D12ObjectDebugName(GetD3D12Heap(memoryBlock), debugName);
	}

	void SetDebugName(RhiOwnedResourceHandle resource, std::wstring_view debugName) noexcept override
	{
		D3D12GpuAllocationRecord* const record = GetD3D12GpuAllocationRecord(resource);
		if (record != nullptr)
		{
			SetD3D12AllocationRecordDebugName(*record, debugName);
		}
	}

private:
	static void SetD3D12ObjectDebugName(ID3D12Object* object, std::wstring_view debugName) noexcept
	{
		if (object == nullptr || debugName.empty())
		{
			return;
		}

		std::wstring ownedName(debugName);
		object->SetName(ownedName.c_str());
	}
};

std::unique_ptr<RenderDiagnostics> CreateD3D12RenderDiagnostics(D3D12Rhi& rhi)
{
	auto objectDiagnostics = std::make_unique<D3D12RenderObjectDiagnostics>();

	return CreateRhiDiagnosticsComposition(std::move(objectDiagnostics), rhi.GetMessageDiagnostics(), rhi.GetMemoryAllocator());
}
