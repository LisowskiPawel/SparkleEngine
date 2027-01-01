// Creates what one D3D12 device allocates from, its binding layouts and its pipelines.

#include "D3D12/Device/D3D12DynamicRhi.h"

#include "D3D12/Commands/D3D12CommandQueue.h"
#include "D3D12/Descriptors/D3D12DescriptorAllocator.h"
#include "D3D12/Device/D3D12Capabilities.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Pipeline/D3D12BindingLayout.h"
#include "D3D12/Pipeline/D3D12Pipeline.h"
#include "D3D12/Pipeline/D3D12RayTracingPipeline.h"
#include "D3D12/RayTracing/D3D12AccelerationStructureAllocator.h"
#include "D3D12/Resources/D3D12ResourceAllocator.h"
#include "D3D12/Resources/D3D12StagingUploader.h"
#include "D3D12/UI/D3D12ImGuiRendererBackend.h"
#include "Presentation/SwapChain.h"
#include "RHI/Public/Presentation/RhiBackBuffer.h"

D3D12DynamicRhi::D3D12DynamicRhi(D3D12Device& device, D3D12GpuMemoryAllocator& memoryAllocator, D3D12DescriptorHeaps& descriptorHeaps, SwapChain& swapChain) noexcept :
	DynamicRhi(memoryAllocator),
	m_device(device)
{
	const auto maximumFramesInFlight = swapChain.GetMaximumFramesInFlight();
	m_capabilities = BuildD3D12Capabilities(device, maximumFramesInFlight);

	auto descriptorAllocator = std::make_unique<D3D12DescriptorAllocator>(device, descriptorHeaps, m_capabilities);
	m_imguiRendererBackend = std::make_unique<D3D12ImGuiRendererBackend>(device, swapChain, *descriptorAllocator);
	m_descriptorAllocator = std::move(descriptorAllocator);
	m_resourceAllocator = std::make_unique<D3D12ResourceAllocator>(memoryAllocator, m_capabilities);
	m_stagingUploader = std::make_unique<D3D12StagingUploader>(memoryAllocator);
	m_accelerationStructureAllocator = std::make_unique<D3D12AccelerationStructureAllocator>(device, memoryAllocator, m_capabilities);
	m_backBuffer = std::make_unique<RhiBackBuffer>(swapChain, *m_descriptorAllocator);
}

std::unique_ptr<RhiBindingLayout> D3D12DynamicRhi::CreateBindingLayout(const RhiBindingLayoutDesc& desc)
{
	auto bindingLayout = CompileD3D12BindingLayout(m_device, desc);
	return bindingLayout;
}

std::unique_ptr<RhiPipeline> D3D12DynamicRhi::CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc)
{
	auto graphicsPipeline = std::make_unique<D3D12Pipeline>(m_device, desc);
	return graphicsPipeline;
}

std::unique_ptr<RhiPipeline> D3D12DynamicRhi::CreateComputePipeline(const RhiComputePipelineDesc& desc)
{
	auto computePipeline = std::make_unique<D3D12Pipeline>(m_device, desc);
	return computePipeline;
}

std::unique_ptr<RhiRayTracingPipeline> D3D12DynamicRhi::CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc)
{
	auto rayTracingPipeline = std::make_unique<D3D12RayTracingPipeline>(m_device, desc);
	return rayTracingPipeline;
}
