// Runs ImGui's own D3D12 renderer on the engine's device and descriptors.

#include "D3D12/UI/D3D12ImGuiRendererBackend.h"

#include "D3D12/Commands/D3D12CommandList.h"
#include "D3D12/Commands/D3D12CommandQueue.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Descriptors/D3D12DescriptorAllocator.h"
#include "D3D12/Device/D3D12Device.h"
#include "Presentation/SwapChain.h"
#include "RHI/Public/Presentation/RhiBackBuffer.h"

#include <backends/imgui_impl_dx12.h>

static void AllocateDescriptor(ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* outCpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* outGpuHandle)
{
	auto* const descriptorAllocator = static_cast<D3D12DescriptorAllocator*>(info->UserData);
	const D3D12DescriptorHandle descriptor = descriptorAllocator->AllocateShaderVisibleDescriptor();
	*outCpuHandle = descriptor.GetCPU();
	*outGpuHandle = descriptor.GetGPU();
}

static void ReleaseDescriptor(ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE)
{
	static_cast<D3D12DescriptorAllocator*>(info->UserData)->RetireShaderVisibleDescriptor(cpuHandle);
}

D3D12ImGuiRendererBackend::D3D12ImGuiRendererBackend(D3D12Device& device, const SwapChain& swapChain, D3D12DescriptorAllocator& descriptorAllocator) noexcept :
	m_device(device),
	m_swapChain(swapChain),
	m_descriptorAllocator(descriptorAllocator)
{
}

bool D3D12ImGuiRendererBackend::InitializeNative()
{
	ImGui_ImplDX12_InitInfo initInfo;
	initInfo.Device = m_device.GetNativeDevice().Get();
	initInfo.CommandQueue = m_device.GetCommandQueue(RhiQueueType::Graphics).GetNativeQueue().Get();

	const auto maximumFramesInFlight = m_swapChain.GetMaximumFramesInFlight();
	initInfo.NumFramesInFlight = static_cast<int>(maximumFramesInFlight);
	initInfo.RTVFormat = D3D12TypeConversions::ToDxgiFormat(kRhiSdrColorFormat);
	initInfo.SrvDescriptorHeap = m_descriptorAllocator.GetShaderResourceDescriptorHeap();
	initInfo.SrvDescriptorAllocFn = &AllocateDescriptor;
	initInfo.SrvDescriptorFreeFn = &ReleaseDescriptor;
	initInfo.UserData = &m_descriptorAllocator;
	const bool bInitializeNative = ImGui_ImplDX12_Init(&initInfo);
	return bInitializeNative;
}

void D3D12ImGuiRendererBackend::BeginNativeFrame() noexcept
{
	ImGui_ImplDX12_NewFrame();
}

std::uint64_t D3D12ImGuiRendererBackend::ResolveNativeTextureId(RhiGpuDescriptorHandle shaderResourceView) noexcept
{
	return shaderResourceView.Value;
}

void D3D12ImGuiRendererBackend::UpdateNativeTexture(ImTextureData& texture) noexcept
{
	ImGui_ImplDX12_UpdateTexture(&texture);
}

void D3D12ImGuiRendererBackend::RenderNativeDrawData(RhiCommandList& commandList, ImDrawData* drawData) noexcept
{
	ID3D12GraphicsCommandList* const nativeCommandList = static_cast<D3D12CommandList&>(commandList).GetD3D12CommandList();
	ImGui_ImplDX12_RenderDrawData(drawData, nativeCommandList);
}

void D3D12ImGuiRendererBackend::ShutdownNative() noexcept
{
	ImGui_ImplDX12_Shutdown();
}
