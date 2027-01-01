// The engine's entry point to the GPU: owns what the active backend allocates from and creates its pipelines.

#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <memory>

class GpuMemoryAllocator;
class ImGuiRendererBackend;
class RhiBindingLayout;
class RhiDescriptorAllocator;
class RhiPipeline;
class RhiBackBuffer;
class RhiRayTracingPipeline;
class RhiRayTracingShaderTable;
class RhiAccelerationStructureAllocator;
class RhiResourceAllocator;
class RhiStagingUploader;
struct RhiBindingLayoutDesc;
struct RhiComputePipelineDesc;
struct RhiGraphicsPipelineDesc;
struct RhiRayTracingPipelineDesc;
struct RhiRayTracingShaderTableDesc;

class SPARKLE_RHI_API DynamicRhi
{
public:
	virtual ~DynamicRhi() noexcept;

	DynamicRhi(const DynamicRhi&) = delete;
	DynamicRhi& operator=(const DynamicRhi&) = delete;
	DynamicRhi(DynamicRhi&&) = delete;
	DynamicRhi& operator=(DynamicRhi&&) = delete;

	const RhiCapabilities& GetCapabilities() const noexcept { return m_capabilities; }

	virtual std::unique_ptr<RhiBindingLayout> CreateBindingLayout(const RhiBindingLayoutDesc& desc) = 0;
	virtual std::unique_ptr<RhiPipeline> CreateGraphicsPipeline(const RhiGraphicsPipelineDesc& desc) = 0;
	virtual std::unique_ptr<RhiPipeline> CreateComputePipeline(const RhiComputePipelineDesc& desc) = 0;
	virtual std::unique_ptr<RhiRayTracingPipeline> CreateRayTracingPipeline(const RhiRayTracingPipelineDesc& desc) = 0;
	std::unique_ptr<RhiRayTracingShaderTable> CreateRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc);

	RhiResourceAllocator& GetResourceAllocator() noexcept { return *m_resourceAllocator; }

	const RhiResourceAllocator& GetResourceAllocator() const noexcept { return *m_resourceAllocator; }

	RhiDescriptorAllocator& GetDescriptorAllocator() noexcept { return *m_descriptorAllocator; }

	const RhiDescriptorAllocator& GetDescriptorAllocator() const noexcept { return *m_descriptorAllocator; }

	RhiStagingUploader& GetStagingUploader() noexcept { return *m_stagingUploader; }

	const RhiStagingUploader& GetStagingUploader() const noexcept { return *m_stagingUploader; }

	RhiAccelerationStructureAllocator& GetAccelerationStructureAllocator() noexcept { return *m_accelerationStructureAllocator; }

	const RhiAccelerationStructureAllocator& GetAccelerationStructureAllocator() const noexcept { return *m_accelerationStructureAllocator; }

	NativeTextureViewInfo GetNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept;

	RhiBackBuffer& GetBackBuffer() noexcept { return *m_backBuffer; }

	const RhiBackBuffer& GetBackBuffer() const noexcept { return *m_backBuffer; }

	ImGuiRendererBackend& GetImGuiRendererBackend() noexcept { return *m_imguiRendererBackend; }

protected:
	explicit DynamicRhi(GpuMemoryAllocator& memoryAllocator) noexcept;

	RhiCapabilities m_capabilities;

	// Destroyed in reverse, so whatever borrows the resource and descriptor allocators goes first.
	std::unique_ptr<RhiResourceAllocator> m_resourceAllocator;
	std::unique_ptr<RhiDescriptorAllocator> m_descriptorAllocator;
	std::unique_ptr<RhiStagingUploader> m_stagingUploader;
	std::unique_ptr<RhiAccelerationStructureAllocator> m_accelerationStructureAllocator;
	std::unique_ptr<RhiBackBuffer> m_backBuffer;
	std::unique_ptr<ImGuiRendererBackend> m_imguiRendererBackend;

private:
	GpuMemoryAllocator& m_memoryAllocator;
};
