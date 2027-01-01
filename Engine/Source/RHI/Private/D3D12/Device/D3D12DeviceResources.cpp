// Assembles the D3D12 device, memory, swap chain and command contexts that carry out the frame of one window.

#include "Device/RhiBackendFactories.h"
#include "RHI/Public/Device/RhiDeviceDesc.h"
#include "RHI/Public/Device/RhiDeviceResources.h"

#include "D3D12/Commands/D3D12CommandQueue.h"
#include "D3D12/Commands/D3D12CommandRecordingContext.h"
#include "D3D12/Descriptors/D3D12DescriptorHeaps.h"
#include "D3D12/Descriptors/D3D12DescriptorAllocator.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Device/D3D12DynamicRhi.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Presentation/D3D12SwapChain.h"

class D3D12DeviceResources final : public RhiDeviceResources
{
public:
	D3D12DeviceResources(Window& window, const RhiDeviceDesc& desc) noexcept;
	~D3D12DeviceResources() noexcept override;

	DynamicRhi& GetDynamicRhi() noexcept override { return m_dynamicRhi; }

	const DynamicRhi& GetDynamicRhi() const noexcept override { return m_dynamicRhi; }

private:
	void* GetExternalCaptureRoot() noexcept override;

	const GraphicsDevice& GetDevice() const noexcept override { return m_device; }

	CommandRecordingContext& GetCommandRecordingContext() noexcept override { return m_commandRecordingContext; }

	GpuMemoryAllocator& GetMemoryAllocator() noexcept override { return m_memoryAllocator; }

	SwapChain& GetSwapChain() noexcept override { return m_swapChain; }

	D3D12Device m_device;
	D3D12GpuMemoryAllocator m_memoryAllocator;
	D3D12DescriptorHeaps m_descriptorHeaps;
	D3D12SwapChain m_swapChain;
	D3D12DynamicRhi m_dynamicRhi;
	D3D12CommandRecordingContext m_commandRecordingContext;
};

std::unique_ptr<RhiDeviceResources> CreateD3D12DeviceResources(Window& window, const RhiDeviceDesc& desc) noexcept
{
	auto d3D12DeviceResources = std::make_unique<D3D12DeviceResources>(window, desc);
	return d3D12DeviceResources;
}

D3D12DeviceResources::D3D12DeviceResources(Window& window, const RhiDeviceDesc& desc) noexcept :
	RhiDeviceResources(desc),
	m_device(desc.InterposerHooks),
	m_memoryAllocator(m_device),
	m_descriptorHeaps(m_device),
	m_swapChain(m_device, window, m_descriptorHeaps),
	m_dynamicRhi(m_device, m_memoryAllocator, m_descriptorHeaps, m_swapChain),
	m_commandRecordingContext(m_device, m_memoryAllocator, static_cast<D3D12DescriptorAllocator&>(m_dynamicRhi.GetDescriptorAllocator()), m_swapChain.GetMaximumFramesInFlight())
{
}

D3D12DeviceResources::~D3D12DeviceResources() noexcept
{
	AssertOwner();
	DiscardCurrentGraphicsRecording();

	// Streamline shutdown requires the native swap chain and device to remain alive.
	m_device.ShutdownInterposer();
}

void* D3D12DeviceResources::GetExternalCaptureRoot() noexcept
{
	auto externalCaptureRoot = m_device.GetNativeDevice().Get();
	return externalCaptureRoot;
}
