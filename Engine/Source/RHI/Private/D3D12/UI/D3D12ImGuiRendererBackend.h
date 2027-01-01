// Runs ImGui's own D3D12 renderer on the engine's device and descriptors.

#pragma once

#include "RHI/Public/UI/ImGuiRendererBackend.h"

class D3D12DescriptorAllocator;
class D3D12Device;
class SwapChain;

class D3D12ImGuiRendererBackend final : public ImGuiRendererBackend
{
public:
	D3D12ImGuiRendererBackend(D3D12Device& device, const SwapChain& swapChain, D3D12DescriptorAllocator& descriptorAllocator) noexcept;

private:
	bool InitializeNative() override;
	void BeginNativeFrame() noexcept override;
	std::uint64_t ResolveNativeTextureId(RhiGpuDescriptorHandle shaderResourceView) noexcept override;
	void UpdateNativeTexture(ImTextureData& texture) noexcept override;
	void RenderNativeDrawData(RhiCommandList& commandList, ImDrawData* drawData) noexcept override;
	void ShutdownNative() noexcept override;

	D3D12Device& m_device;
	const SwapChain& m_swapChain;
	D3D12DescriptorAllocator& m_descriptorAllocator;
};
