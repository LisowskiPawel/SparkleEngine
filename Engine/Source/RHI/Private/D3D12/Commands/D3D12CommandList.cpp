#include "D3D12/Commands/D3D12CommandList.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
#endif

#include "D3D12/Device/D3D12DynamicRhi.h"
#if SPARKLE_RHI_WITH_D3D12_PIX_EVENTS
#include "D3D12/Diagnostics/D3D12PixEvents.h"
#endif
#include "D3D12/Pipeline/D3D12BindingLayout.h"
#include "D3D12/Pipeline/D3D12Pipeline.h"

#include <cassert>
#include <string>

D3D12CommandList::D3D12CommandList(D3D12DynamicRhi& owner, D3D12RecordingUploadAllocator& uploadPage, ID3D12GraphicsCommandList7* commandList, RhiQueueType queueType) noexcept :
	RhiCommandList(queueType),
	m_owner(owner),
	m_commandList(commandList),
	m_recordingUploadPage(uploadPage)
{
	assert(commandList != nullptr);
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	m_gpuCrash = D3D12GpuCrashContext::CreateIfEnabled(commandList, queueType);
	#endif
}

D3D12CommandList::~D3D12CommandList() noexcept = default;

RhiBackendApi D3D12CommandList::GetBackendApi() const noexcept
{
	return RhiBackendApi::D3D12;
}

RhiRecordingResourceLifetime* D3D12CommandList::RetainResource(RhiResourceHandle resource) noexcept
{
	return m_owner.BeginResourceTracking(resource, IsCoordinatorRecording());
}

NativeGraphicsCommandListHandle D3D12CommandList::GetNativeHandle() const noexcept
{
	return NativeGraphicsCommandListHandle{m_commandList};
}

bool D3D12CommandList::SupportsDiagnosticScopes() const noexcept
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

void D3D12CommandList::BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color) noexcept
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

void D3D12CommandList::EndDiagnosticScope() noexcept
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

void D3D12CommandList::InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color) noexcept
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

void D3D12CommandList::SetPipeline(const RhiPipeline& pipeline) noexcept
{
	const auto& d3d12Pipeline = static_cast<const D3D12Pipeline&>(pipeline);
	m_commandList->SetPipelineState(d3d12Pipeline.Get().Get());
	const auto topology = d3d12Pipeline.GetPrimitiveTopology();
	if (topology != D3D_PRIMITIVE_TOPOLOGY_UNDEFINED)
	{
		m_commandList->IASetPrimitiveTopology(topology);
	}
}

void D3D12CommandList::SetBindingLayout(RhiBindPoint bindPoint, const RhiBindingLayout& bindingLayout) noexcept
{
	const auto& nativeLayout = static_cast<const D3D12BindingLayout&>(bindingLayout);
	ID3D12RootSignature* const signature = nativeLayout.GetRootSignature();
	if (bindPoint == RhiBindPoint::Graphics)
	{
		m_commandList->SetGraphicsRootSignature(signature);
	}
	else
	{
		m_commandList->SetComputeRootSignature(signature);
	}
}

void D3D12CommandList::ResetBoundState() noexcept
{
	m_boundRayTracingPipeline = nullptr;
}

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
void D3D12CommandList::BeginDiagnosticRecording() noexcept
{
	if (m_gpuCrash != nullptr)
	{
		m_gpuCrash->Reset();
	}
}
#endif
