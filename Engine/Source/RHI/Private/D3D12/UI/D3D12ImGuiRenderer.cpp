#include "PCH.h"

#include "D3D12/UI/D3D12ImGuiRenderer.h"

#include "RHI/Public/Commands/RhiCommandList.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Presentation/D3D12SwapChain.h"
#include "D3D12/Descriptors/D3D12DescriptorService.h"
#include "Device/RhiImGuiContext.h"
#include "D3D12/D3D12TypeConversions.h"
#include "RHI/Public/Presentation/RhiPresentationDefaults.h"

#include <backends/imgui_impl_dx12.h>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12ImGuiBackendLogger, "RHI.D3D12.ImGui");

D3D12ImGuiRenderer::D3D12ImGuiRenderer(D3D12Device& device, D3D12SwapChain& swapChain, D3D12DescriptorService& descriptors) noexcept :
	m_device(device),
	m_swapChain(swapChain),
	m_descriptorService(descriptors)
{
}

void D3D12ImGuiRenderer::Initialize()
{
	if (m_imguiContext != nullptr)
	{
		return;
	}

	ImGuiContext* previousContext = AcquireImGuiContext(m_imguiContext, m_bOwnsContext);

	InitializeRendererBackend(previousContext);
	RestoreImGuiContext(previousContext);
}

void D3D12ImGuiRenderer::InitializeRendererBackend(ImGuiContext* previousContext)
{
	ImGui_ImplDX12_InitInfo initInfo = {};
	initInfo.Device = m_device.GetNativeDevice().Get();
	initInfo.CommandQueue = m_device.GetCommandQueue().Get();
	initInfo.NumFramesInFlight = static_cast<int>(m_swapChain.GetMaximumFramesInFlight());
	initInfo.RTVFormat = D3D12TypeConversions::ToDxgiFormat(RhiPresentationDefaults::SdrColorFormat);
	initInfo.DSVFormat = D3D12TypeConversions::ToDxgiFormat(PixelFormat::Unknown);
	initInfo.SrvDescriptorHeap = m_descriptorService.GetShaderResourceDescriptorHeap();
	initInfo.SrvDescriptorAllocFn = &D3D12ImGuiRenderer::AllocateDescriptor;
	initInfo.SrvDescriptorFreeFn = &D3D12ImGuiRenderer::ReleaseDescriptor;
	initInfo.UserData = &m_descriptorService;

	if (!ImGui_ImplDX12_Init(&initInfo))
	{
		RestoreImGuiContext(previousContext);
		ReleaseImGuiContext(m_imguiContext, m_bOwnsContext);
		Diagnostics::Fatal(g_d3d12ImGuiBackendLogger, __FILE__, __LINE__, "ImGui D3D12 renderer initialization failed.");
	}
}

void D3D12ImGuiRenderer::BeginFrame() noexcept
{
	ImGuiContext* previousContext = ActivateImGuiContext(m_imguiContext);
	ImGui_ImplDX12_NewFrame();
	RestoreImGuiContext(previousContext);
}

std::uint64_t D3D12ImGuiRenderer::ResolveTextureId(RhiGpuDescriptorHandle shaderResourceView) noexcept
{
	return shaderResourceView.Value;
}

void D3D12ImGuiRenderer::UpdateTexture(ImTextureData& texture) noexcept
{
	ImGuiContext* previousContext = ActivateImGuiContext(m_imguiContext);
	ImGui_ImplDX12_UpdateTexture(&texture);
	RestoreImGuiContext(previousContext);
}

void D3D12ImGuiRenderer::RenderDrawData(RhiCommandList& commandList, ImDrawData* drawData) noexcept
{
	ImGuiContext* previousContext = ActivateImGuiContext(m_imguiContext);
	const NativeGraphicsCommandListHandle nativeCommandList = commandList.GetNativeHandle();
	RenderNativeDrawData(nativeCommandList, drawData);
	RestoreImGuiContext(previousContext);
}

void D3D12ImGuiRenderer::RenderNativeDrawData(NativeGraphicsCommandListHandle commandList, ImDrawData* drawData) noexcept
{
	ID3D12GraphicsCommandList* nativeCommandList = D3D12TypeConversions::ToGraphicsCommandList(commandList);
	if (nativeCommandList == nullptr || drawData == nullptr)
	{
		return;
	}

	ImGui_ImplDX12_RenderDrawData(drawData, nativeCommandList);
}

void D3D12ImGuiRenderer::Shutdown() noexcept
{
	if (m_imguiContext == nullptr)
	{
		return;
	}
	ImGuiContext* previousContext = ActivateImGuiContext(m_imguiContext);
	ImGui_ImplDX12_InvalidateDeviceObjects();
	ImGui_ImplDX12_Shutdown();
	RestoreImGuiContext(previousContext);
	ReleaseImGuiContext(m_imguiContext, m_bOwnsContext);
}

void D3D12ImGuiRenderer::AllocateDescriptor(ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* outCpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* outGpuHandle)
{
	auto* descriptors = static_cast<D3D12DescriptorService*>(info->UserData);
	const D3D12DescriptorHandle allocation = descriptors->AllocateShaderVisibleDescriptor();
	*outCpuHandle = allocation.GetCPU();
	*outGpuHandle = allocation.GetGPU();
}

void D3D12ImGuiRenderer::ReleaseDescriptor(ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE)
{
	auto* descriptors = static_cast<D3D12DescriptorService*>(info->UserData);
	descriptors->RetireShaderVisibleDescriptor(cpuHandle);
}
