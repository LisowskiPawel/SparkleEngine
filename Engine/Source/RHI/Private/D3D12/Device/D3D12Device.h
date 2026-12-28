// The D3D12 adapter, device and queues, with the debug layer and the interposer that wrap them.

#pragma once

#include "Device/GraphicsDevice.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <memory>

using Microsoft::WRL::ComPtr;

#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
class D3D12DebugLayer;
#endif
class D3D12CommandQueue;

class D3D12Device final : public GraphicsDevice
{
public:
	explicit D3D12Device(const RhiInterposerHooks& interposerHooks) noexcept;
	~D3D12Device() noexcept override;

	// Logs the removal reason and the DRED data of a removed device; does nothing while the device is alive.
	void LogCrashDiagnostics() noexcept;
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	void ObserveGpuCrash(HRESULT result) noexcept;
#endif

	const ComPtr<IDXGIFactory7>& GetDxgiFactory() const noexcept { return m_dxgiFactory; }

	const ComPtr<IDXGIAdapter1>& GetAdapter() const noexcept { return m_adapter; }

	const ComPtr<ID3D12Device10>& GetNativeDevice() const noexcept { return m_device; }

	D3D12CommandQueue& GetCommandQueue(RhiQueueType queueType) const noexcept;
	ID3D12CommandQueue* GetPresentationCommandQueue() const noexcept;
	bool TryUpgradeInterposerInterface(RhiInterposerInterfaceKind kind, IUnknown* nativeInterface, REFIID requestedInterface, void** upgradedInterface) noexcept;
	bool TryResolveNativeInterface(RhiInterposerInterfaceKind kind, IUnknown* externalInterface, REFIID requestedInterface, void** nativeInterface) noexcept;

private:
	void InitializeDebugLayer() noexcept;
	void SelectAdapter() noexcept;
	void CreateFactory();
	void CreateDevice();

	void RequireShaderModel66() const noexcept;
	void BuildRayTracingCapabilities() noexcept;
	void CreateCommandQueues();
	ComPtr<ID3D12CommandQueue> CreateInterposerGraphicsQueue() noexcept;

#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
	std::unique_ptr<D3D12DebugLayer> m_debugLayer;
#endif

	ComPtr<IDXGIFactory7> m_dxgiFactory;
	ComPtr<IDXGIAdapter1> m_adapter;
	ComPtr<ID3D12Device10> m_device;
	ComPtr<ID3D12Device10> m_externalDevice;
	ComPtr<ID3D12CommandQueue> m_externalCommandQueue;
};
