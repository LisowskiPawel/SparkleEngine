// Translates recorded RHI commands into one D3D12 graphics command list.

#include "D3D12/Commands/D3D12CommandList.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
#endif

#if SPARKLE_RHI_WITH_D3D12_PIX_EVENTS
  #include "D3D12/Diagnostics/D3D12DebugEvents.h"
#endif
#include "D3D12/Pipeline/D3D12BindingLayout.h"
#include "D3D12/Pipeline/D3D12Pipeline.h"

#include <string>

D3D12CommandList::D3D12CommandList(
	RhiQueueType queueType,
	GpuMemoryAllocator& memoryAllocator,
	RecordingUploadAllocator& uploads,
	const D3D12DescriptorAllocator& descriptorAllocator,
	ID3D12GraphicsCommandList7* commandList) noexcept :
	RhiCommandList(queueType, memoryAllocator, uploads),
	m_descriptorAllocator(descriptorAllocator),
	m_commandList(commandList)
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	m_gpuCrash = D3D12GpuCrashContext::CreateIfEnabled(commandList, queueType);
#endif
}

D3D12CommandList::~D3D12CommandList() noexcept = default;

RhiBackendApi D3D12CommandList::GetBackendApi() const noexcept
{
	return RhiBackendApi::D3D12;
}

NativeGraphicsCommandListHandle D3D12CommandList::GetNativeHandle() const noexcept
{
	auto nativeHandle = NativeGraphicsCommandListHandle{m_commandList};
	return nativeHandle;
}

bool D3D12CommandList::SupportsDiagnosticScopes() const noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const bool bHasGpuCrash = m_gpuCrash != nullptr;
	if (bHasGpuCrash)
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

void D3D12CommandList::BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const bool bHasGpuCrash = m_gpuCrash != nullptr;
	if (bHasGpuCrash)
	{
		m_gpuCrash->Begin(label);
	}
#endif
#if SPARKLE_RHI_WITH_D3D12_PIX_EVENTS
	const std::string ownedLabel(label);
	const auto eventColor = D3D12DebugEvents::ToColor(color);
	D3D12DebugEvents::BeginEvent(m_commandList, eventColor, ownedLabel.c_str());
#endif
}

void D3D12CommandList::EndDiagnosticScope() noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const bool bHasGpuCrash = m_gpuCrash != nullptr;
	if (bHasGpuCrash)
	{
		m_gpuCrash->End();
	}
#endif
#if SPARKLE_RHI_WITH_D3D12_PIX_EVENTS
	D3D12DebugEvents::EndEvent(m_commandList);
#endif
}

void D3D12CommandList::InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const bool bHasGpuCrash = m_gpuCrash != nullptr;
	if (bHasGpuCrash)
	{
		m_gpuCrash->Insert(label);
	}
#endif
#if SPARKLE_RHI_WITH_D3D12_PIX_EVENTS
	const bool bLabelEmpty = label.empty();
	if (bLabelEmpty)
	{
		return;
	}

	const std::string ownedLabel(label);
	const auto markerColor = D3D12DebugEvents::ToColor(color);
	D3D12DebugEvents::SetMarker(m_commandList, markerColor, ownedLabel.c_str());
#endif
}

void D3D12CommandList::SetPipeline(const RhiPipeline& pipeline) noexcept
{
	const auto& d3d12Pipeline = static_cast<const D3D12Pipeline&>(pipeline);
	const auto pipelineState = d3d12Pipeline.Get().Get();
	m_commandList->SetPipelineState(pipelineState);

	const auto topology = d3d12Pipeline.GetPrimitiveTopology();
	const bool bTopologyDiffers = topology != D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
	if (bTopologyDiffers)
	{
		m_commandList->IASetPrimitiveTopology(topology);
	}
}

void D3D12CommandList::SetBindingLayout(RhiBindPoint bindPoint, const RhiBindingLayout& bindingLayout) noexcept
{
	const auto& nativeLayout = static_cast<const D3D12BindingLayout&>(bindingLayout);
	ID3D12RootSignature* const signature = nativeLayout.GetRootSignature();
	const bool bIsGraphics = bindPoint == RhiBindPoint::Graphics;
	if (bIsGraphics)
	{
		m_commandList->SetGraphicsRootSignature(signature);
	}
	else
	{
		m_commandList->SetComputeRootSignature(signature);
	}
}

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
void D3D12CommandList::BeginDiagnosticRecording() noexcept
{
	const bool bHasGpuCrash = m_gpuCrash != nullptr;
	if (bHasGpuCrash)
	{
		m_gpuCrash->Reset();
	}
}
#endif
