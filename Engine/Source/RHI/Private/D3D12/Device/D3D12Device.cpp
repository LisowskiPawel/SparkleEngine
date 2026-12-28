// The D3D12 adapter, device and queues, with the debug layer and the interposer that wrap them.

#include "D3D12/Device/D3D12Device.h"

#include "D3D12/Commands/D3D12CommandQueue.h"
#include "D3D12/Diagnostics/D3D12DebugLayer.h"

D3D12Device::D3D12Device(const RhiInterposerHooks& interposerHooks) noexcept :
	GraphicsDevice(interposerHooks)
{
	InitializeDebugLayer();
	CreateFactory();
	CreateDevice();
	RequireShaderModel66();
	CreateCommandQueues();
}

D3D12Device::~D3D12Device() noexcept
{
	m_queues = {};

	m_externalCommandQueue.Reset();
	m_externalDevice.Reset();

#if ENGINE_GPU_VALIDATION
	m_debugLayer->ReportLiveDeviceObjects(*m_device.Get());
#endif

	m_device.Reset();
	m_adapter.Reset();
	m_dxgiFactory.Reset();

#if ENGINE_GPU_VALIDATION
	m_debugLayer->ReportLiveDXGIObjects();
#endif
}
