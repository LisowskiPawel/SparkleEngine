// The DXGI flip-model swap chain of one window, its render-target views and its frame-latency wait.

#pragma once

#include "D3D12/Descriptors/D3D12DescriptorHandle.h"
#include "Presentation/SwapChain.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <vector>

using Microsoft::WRL::ComPtr;

class D3D12DescriptorHeaps;
class D3D12Device;

class D3D12SwapChain final : public SwapChain
{
public:
	D3D12SwapChain(D3D12Device& device, Window& window, D3D12DescriptorHeaps& descriptorHeaps);
	~D3D12SwapChain() noexcept override;

	void WaitForPresentationSlot() noexcept override;
	bool AcquireBackBuffer(RhiCommandList& commandList, std::uint32_t frameIndex) noexcept override;
	void Present() noexcept override;

	RhiResourceHandle GetBackBuffer() const noexcept override;
	RhiCpuDescriptorHandle GetBackBufferView() const noexcept override;
	RhiViewport GetViewport() const noexcept override;

private:
	struct BackBuffer final
	{
		ComPtr<ID3D12Resource> Resource;
		D3D12DescriptorHandle RenderTargetView;
	};

	void ResizeNative() noexcept override;
	void Create();

	// False when the interposer is inactive or cannot wrap the swap chain.
	bool TryCreateInterposed(const DXGI_SWAP_CHAIN_DESC1& desc);
	void LoadBackBuffers();
	UINT ComputeSwapChainFlags() const noexcept;

	// What the frame presents to: the interposer's wrapper when there is one.
	IDXGISwapChain3& GetPresentationInterface() const noexcept;

	D3D12Device& m_device;
	D3D12DescriptorHeaps& m_descriptorHeaps;
	const bool m_bAllowsTearing;
	ComPtr<IDXGISwapChain3> m_swapChain;
	ComPtr<IDXGISwapChain3> m_externalSwapChain;
	std::vector<BackBuffer> m_backBuffers;
	UINT m_currentBackBufferIndex = 0;
	HANDLE m_waitableObject = nullptr;
};
