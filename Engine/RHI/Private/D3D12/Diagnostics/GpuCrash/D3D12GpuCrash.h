#pragma once

#include <d3d12.h>
#include <GFSDK_Aftermath.h>
#include "Diagnostics/GpuCrash/GpuCrashMarkers.h"
#include "Commands/RhiQueue.h"
#include <memory>
#include <string_view>

class D3D12DebugLayer;
class GpuCrashSession;

namespace D3D12GpuCrash
{
	void Initialize(ID3D12Device* device);
	void Shader(const D3D12_SHADER_BYTECODE& code) noexcept;
	void Resource(ID3D12Resource* resource) noexcept;
	void ObserveLoss(ID3D12Device* device, HRESULT result, D3D12DebugLayer* diagnostics) noexcept;
	void ObserveLoss(ID3D12DeviceChild* source, HRESULT result, D3D12DebugLayer* diagnostics) noexcept;
}

class D3D12GpuCrashContext final
{
public:
	static std::unique_ptr<D3D12GpuCrashContext> CreateIfEnabled(ID3D12GraphicsCommandList* commands, ERhiQueueType queue);
	~D3D12GpuCrashContext();
	D3D12GpuCrashContext(const D3D12GpuCrashContext&) = delete;
	D3D12GpuCrashContext& operator=(const D3D12GpuCrashContext&) = delete;
	void Begin(std::string_view label) noexcept;
	void End() noexcept;
	void Insert(std::string_view label) noexcept;
	void Reset() noexcept;

private:
	D3D12GpuCrashContext(GpuCrashSession& session, ID3D12GraphicsCommandList* commands, ERhiQueueType queue);
	void Emit(const void* token) noexcept;
	GpuCrashSession& m_session;
	GFSDK_Aftermath_ContextHandle m_context = nullptr;
	PFN_GFSDK_Aftermath_ReleaseContextHandle m_release = nullptr;
	PFN_GFSDK_Aftermath_SetEventMarker m_marker = nullptr;
	GpuCrashScopes m_scopes;
	std::uint64_t m_contextId = 0;
	std::uint64_t m_recordingId = 0;
	ERhiQueueType m_queue;
};
