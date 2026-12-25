#pragma once

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <array>
#include <cstdint>
#include <memory>
#include <span>

#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Interop/RhiInterposerHooks.h"
#include "RHI/Public/RayTracing/RhiRayTracingDesc.h"

using Microsoft::WRL::ComPtr;

struct RhiDiagnosticMessage;

#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
class D3D12DebugLayer;
#endif

class D3D12GpuMemoryAllocator;
class D3D12CommandQueue;

class D3D12Device final
{
public:
	explicit D3D12Device(RhiInterposerHooks interposerHooks = {}) noexcept;

	~D3D12Device() noexcept;

	D3D12Device(const D3D12Device&) = delete;
	D3D12Device& operator=(const D3D12Device&) = delete;
	D3D12Device(D3D12Device&&) = delete;
	D3D12Device& operator=(D3D12Device&&) = delete;

	RhiSubmissionToken SubmitCommandLists(RhiQueueType queueType, std::span<ID3D12CommandList* const> commandLists, const RhiSubmissionState& dependencies = {}) noexcept;
	RhiSubmissionToken SignalQueue(RhiQueueType queueType) noexcept;

	void SetCurrentFrameIndex(uint32_t frameInFlightIndex) noexcept;
	uint32_t GetCurrentFrameIndex() const noexcept;

	void QueueWait(RhiQueueType waitQueue, RhiSubmissionToken executionToken) noexcept;
	void WaitForSubmission(RhiSubmissionToken token) noexcept;
	bool IsSubmissionComplete(RhiSubmissionToken token) const noexcept;
	RhiSubmissionToken GetLastSubmittedToken(RhiQueueType queueType) const noexcept;
	std::uint64_t GetCompletedSubmissionValue(RhiQueueType queueType) const noexcept;

	void WaitForIdle() noexcept;
	bool TryPopDebugMessage(RhiDiagnosticMessage& outMessage) noexcept;
	bool SupportsCrashDiagnostics() const noexcept;

	void CollectCrashDiagnostics() noexcept;
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	void ObserveGpuCrash(HRESULT result) noexcept;
	#endif

	void CheckShaderModel6Support() const noexcept;
	RhiRayTracingCapabilities GetRayTracingCapabilities() const noexcept;

	const ComPtr<IDXGIFactory7>& GetDxgiFactory() const noexcept;
	const ComPtr<IDXGIAdapter1>& GetAdapter() const noexcept;
	const ComPtr<ID3D12Device10>& GetNativeDevice() const noexcept;
	const ComPtr<ID3D12CommandQueue>& GetCommandQueue() const noexcept;
	const ComPtr<ID3D12CommandQueue>& GetCommandQueue(RhiQueueType queueType) const noexcept;
	ID3D12CommandQueue* GetPresentationCommandQueue() const noexcept;
	D3D12GpuMemoryAllocator& GetMemoryAllocator() noexcept;
	const D3D12GpuMemoryAllocator& GetMemoryAllocator() const noexcept;
	bool TryUpgradeInterposerInterface(RhiInterposerInterfaceKind kind, IUnknown* nativeInterface, REFIID requestedInterface, void** upgradedInterface) noexcept;
	bool TryResolveNativeInterface(RhiInterposerInterfaceKind kind, IUnknown* externalInterface, REFIID requestedInterface, void** nativeInterface) noexcept;
	void NotifyInterposerPresentationReady(bool bReady) noexcept;
	void ShutdownInterposer() noexcept;
	void NotifyFrameLatencyMarker(RhiFrameLatencyMarker marker, std::uint64_t frameId) noexcept;

private:
	void InitializeDebugLayer() noexcept;
	void InitializeDeviceDiagnostics() noexcept;
	void SelectAdapter() noexcept;
	void CreateFactory();
	void CreateDevice();
	void CreateMemoryAllocator();
	void BuildRayTracingCapabilities() noexcept;
	void CreateCommandQueues();
	ComPtr<ID3D12CommandQueue> CreateInterposerGraphicsQueue() noexcept;
	void DisableInterposer() noexcept;

	#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
	std::unique_ptr<D3D12DebugLayer> m_debugMessenger;
	#endif

	ComPtr<IDXGIFactory7> m_dxgiFactory = nullptr;
	ComPtr<IDXGIAdapter1> m_adapter = nullptr;
	ComPtr<ID3D12Device10> m_device = nullptr;
	ComPtr<ID3D12Device10> m_externalDevice = nullptr;
	std::unique_ptr<D3D12GpuMemoryAllocator> m_memoryAllocator;
	std::array<std::unique_ptr<D3D12CommandQueue>, RhiQueueTypeCount> m_queues{};
	ComPtr<ID3D12CommandQueue> m_externalCommandQueue = nullptr;
	uint32_t m_currentFrameIndex = 0;
	D3D_FEATURE_LEVEL m_desiredD3DFeatureLevel = D3D_FEATURE_LEVEL_12_1;
	RhiRayTracingCapabilities m_rayTracingCapabilities = {};
	RhiInterposerHooks m_interposerHooks = {};
	bool m_bInterposerActive = false;
};
