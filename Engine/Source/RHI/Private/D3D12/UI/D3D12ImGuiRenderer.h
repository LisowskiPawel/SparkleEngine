#pragma once

#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "RHI/Public/Device/RhiImGuiRenderer.h"

#include <cstdint>
#include <d3d12.h>

struct ImDrawData;
struct ImGuiContext;
struct ImGui_ImplDX12_InitInfo;

class D3D12Device;
class D3D12SwapChain;
class D3D12DescriptorService;

class D3D12ImGuiRenderer final : public RhiImGuiRenderer
{
public:
	D3D12ImGuiRenderer(D3D12Device& device, D3D12SwapChain& swapChain, D3D12DescriptorService& descriptors) noexcept;

	void Initialize() override;
	void BeginFrame() noexcept override;
	std::uint64_t ResolveTextureId(RhiGpuDescriptorHandle shaderResourceView) noexcept override;
	void UpdateTexture(ImTextureData& texture) noexcept override;
	void RenderDrawData(RhiCommandList& commandList, ImDrawData* drawData) noexcept override;
	void Shutdown() noexcept override;

private:
	void InitializeRendererBackend(ImGuiContext* previousContext);
	void RenderNativeDrawData(NativeGraphicsCommandListHandle commandList, ImDrawData* drawData) noexcept;
	static void AllocateDescriptor(ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* outCpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* outGpuHandle);
	static void ReleaseDescriptor(ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle);

	D3D12Device& m_device;
	D3D12SwapChain& m_swapChain;
	D3D12DescriptorService& m_descriptorService;
	ImGuiContext* m_imguiContext = nullptr;
	bool m_bOwnsContext = false;
};
