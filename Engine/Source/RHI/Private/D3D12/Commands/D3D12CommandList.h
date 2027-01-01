// Translates recorded RHI commands into one D3D12 graphics command list.

#pragma once

#include "RHI/Public/Commands/RhiCommandList.h"

#include <string_view>
#include <d3d12.h>
#include <cstdint>

class D3D12DescriptorAllocator;
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
class D3D12GpuCrashContext;
#endif

class D3D12CommandList final : public RhiCommandList
{
public:
	D3D12CommandList(
		RhiQueueType queueType,
		GpuMemoryAllocator& memoryAllocator,
		RecordingUploadAllocator& uploads,
		const D3D12DescriptorAllocator& descriptorAllocator,
		ID3D12GraphicsCommandList7* commandList) noexcept;
	~D3D12CommandList() noexcept override;

	RhiBackendApi GetBackendApi() const noexcept override;

	ID3D12GraphicsCommandList7* GetD3D12CommandList() const noexcept { return m_commandList; }

	NativeGraphicsCommandListHandle GetNativeHandle() const noexcept override;

	bool SupportsDiagnosticScopes() const noexcept override;
	void BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color) noexcept override;
	void EndDiagnosticScope() noexcept override;
	void InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color) noexcept override;
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	void BeginDiagnosticRecording() noexcept;
#endif

	void SetPipeline(const RhiPipeline& pipeline) noexcept override;
	void SetBindingLayout(RhiBindPoint bindPoint, const RhiBindingLayout& bindingLayout) noexcept override;
	void BindAccelerationStructure(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept override;
	void BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableHandle tableBinding) noexcept override;
	void BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept override;

	void BeginRasterPass(std::span<const RhiRasterColorAttachment> colors, const RhiRasterDepthStencilAttachment& depthStencil = {}) noexcept override;
	void EndRasterPass() noexcept override;
	void SetViewport(const RhiViewport& viewport) noexcept override;
	void SetScissorRect(const RhiRect& rect) noexcept override;

	void DrawIndexedInstanced(
		std::uint32_t indexCountPerInstance,
		std::uint32_t instanceCount,
		std::uint32_t startIndexLocation,
		std::int32_t baseVertexLocation,
		std::uint32_t startInstanceLocation) noexcept override;
	void Dispatch(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ) noexcept override;

private:
	void RecordRayTracingPipeline(const RhiRayTracingPipeline& pipeline) noexcept override;
	bool RecordConstantBuffer(RhiBindPoint bindPoint, std::uint32_t bindingIndex, const GpuAllocationRecord& page, std::uint64_t offsetInBytes, std::uint32_t sizeInBytes) noexcept override;
	void RecordVertexBuffer(const RhiVertexBufferView& view) noexcept override;
	void RecordIndexBuffer(const RhiIndexBufferView& view) noexcept override;

	void RecordTraceRays(const RhiTraceRaysDesc& desc) noexcept override;
	void RecordBlasBuild(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept override;
	void RecordTlasBuild(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, RhiTlasBuildMode buildMode) noexcept override;

	void RecordCopy(RhiResourceHandle destination, RhiResourceHandle source) noexcept override;
	void RecordTextureToBufferCopy(RhiResourceHandle destinationBuffer, RhiResourceHandle sourceTexture, const RhiTextureBufferLayout& layout) noexcept override;

	void RecordTransition(RhiResourceHandle resource, RhiResourceState before, RhiResourceState after) noexcept override;
	void RecordUnorderedAccessBarrier(RhiResourceHandle resource) noexcept override;

	static D3D12_GPU_VIRTUAL_ADDRESS ResolveBufferAddress(RhiResourceHandle handle, std::uint64_t offsetInBytes = 0) noexcept;
	D3D12_RESOURCE_STATES ResolveResourceState(RhiResourceState state) const noexcept;

	const D3D12DescriptorAllocator& m_descriptorAllocator;
	ID3D12GraphicsCommandList7* const m_commandList;
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	std::unique_ptr<D3D12GpuCrashContext> m_gpuCrash;
#endif
};
