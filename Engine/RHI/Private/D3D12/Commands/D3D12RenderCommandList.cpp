#include "D3D12/Commands/D3D12RenderCommandList.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
#endif

#include "D3D12/D3D12RenderHardwareInterface.h"
#if SPARKLE_RHI_WITH_D3D12_PIX_EVENTS
  #include "D3D12/Diagnostics/D3D12PixEvents.h"
#endif
#include "D3D12/Pipeline/D3D12BindingLayout.h"
#include "D3D12/Pipeline/D3D12Pipeline.h"
#include "Interop/RhiInteropService.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <string>

D3D12RenderCommandList::D3D12RenderCommandList(D3D12RenderHardwareInterface& owner, ID3D12GraphicsCommandList7* commandList, ERhiQueueType queueType) noexcept :
    m_owner(owner),
    m_commandList(commandList),
    m_queueType(queueType)
{
	assert(commandList != nullptr);
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	m_gpuCrash = D3D12GpuCrashContext::CreateIfEnabled(commandList, queueType);
#endif
}

D3D12RenderCommandList::~D3D12RenderCommandList() noexcept = default;

ERhiBackendApi D3D12RenderCommandList::GetBackendApi() const noexcept
{
	return ERhiBackendApi::D3D12;
}

RhiRecordingResourceLifetime* D3D12RenderCommandList::RetainResource(RhiResourceHandle resource) noexcept
{
	return m_owner.BeginResourceTracking(resource, m_recordingOwner == RhiCommandRecordingOwner::Coordinator);
}

NativeGraphicsCommandListHandle D3D12RenderCommandList::GetNativeHandle(const RhiNativeInteropRequest& request) const noexcept
{
	return IsRhiNativeInteropRequestValid(request) ? NativeGraphicsCommandListHandle{m_commandList} : NativeGraphicsCommandListHandle{};
}

bool D3D12RenderCommandList::SupportsDiagnosticScopes() const noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	if (m_gpuCrash != nullptr)
	{
		return true;
	}
#endif
#if SPARKLE_RHI_WITH_D3D12_PIX_EVENTS
	return true;
#else
	return false;
#endif
}

void D3D12RenderCommandList::BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	if (m_gpuCrash != nullptr)
	{
		m_gpuCrash->Begin(label);
	}
#endif
#if SPARKLE_RHI_WITH_D3D12_PIX_EVENTS
	const std::string ownedLabel(label);
	D3D12PixEvents::BeginEvent(m_commandList, D3D12PixEvents::ToColor(color), ownedLabel.c_str());
#endif
}

void D3D12RenderCommandList::EndDiagnosticScope() noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	if (m_gpuCrash != nullptr)
	{
		m_gpuCrash->End();
	}
#endif
#if SPARKLE_RHI_WITH_D3D12_PIX_EVENTS
	D3D12PixEvents::EndEvent(m_commandList);
#endif
}

void D3D12RenderCommandList::InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	if (m_gpuCrash != nullptr)
	{
		m_gpuCrash->Insert(label);
	}
#endif
#if SPARKLE_RHI_WITH_D3D12_PIX_EVENTS
	if (label.empty())
	{
		return;
	}

	const std::string ownedLabel(label);
	D3D12PixEvents::SetMarker(m_commandList, D3D12PixEvents::ToColor(color), ownedLabel.c_str());
#endif
}

void D3D12RenderCommandList::SetShaderVisibleDescriptorHeaps(std::uint32_t heapCount, ID3D12DescriptorHeap* const* heaps) noexcept
{
	std::array<ID3D12DescriptorHeap*, 2> nativeHeaps{};
	const std::uint32_t clampedHeapCount = std::min<std::uint32_t>(heapCount, static_cast<std::uint32_t>(nativeHeaps.size()));
	for (std::uint32_t index = 0; index < clampedHeapCount; ++index)
	{
		nativeHeaps[index] = heaps[index];
	}

	m_commandList->SetDescriptorHeaps(clampedHeapCount, nativeHeaps.data());
}

void D3D12RenderCommandList::SetPipeline(const RenderPipeline& pipeline) noexcept
{
	const auto& d3d12Pipeline = static_cast<const D3D12Pipeline&>(pipeline);
	m_commandList->SetPipelineState(d3d12Pipeline.Get().Get());
	const auto topology = d3d12Pipeline.GetPrimitiveTopology();
	if (topology != D3D_PRIMITIVE_TOPOLOGY_UNDEFINED)
	{
		m_commandList->IASetPrimitiveTopology(topology);
	}
}

void D3D12RenderCommandList::SetBindingLayout(ERhiBindPoint bindPoint, const RenderBindingLayout& bindingLayout) noexcept
{
	const auto& nativeLayout = static_cast<const D3D12BindingLayout&>(bindingLayout);
	ID3D12RootSignature* const signature = nativeLayout.GetRootSignature();
	if (bindPoint == ERhiBindPoint::Graphics)
	{
		m_commandList->SetGraphicsRootSignature(signature);
	}
	else
	{
		m_commandList->SetComputeRootSignature(signature);
	}
}

void D3D12RenderCommandList::ResetBoundState() noexcept
{
	m_boundRayTracingPipeline = nullptr;
}

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
void D3D12RenderCommandList::BeginDiagnosticRecording() noexcept
{
	if (m_gpuCrash != nullptr)
	{
		m_gpuCrash->Reset();
	}
}
#endif
