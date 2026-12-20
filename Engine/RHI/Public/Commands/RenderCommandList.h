#pragma once

#include "../Core/RhiBackendApi.h"
#include "RhiQueue.h"
#include "../Descriptors/RhiDescriptorHandles.h"
#include "../Diagnostics/RhiDiagnostics.h"
#include "../Interop/ResourceState.h"
#include "../Interop/RhiNativeHandles.h"
#include "../RayTracing/RhiAccelerationStructureDesc.h"
#include "../RayTracing/RhiTlasDesc.h"
#include "../Resources/RhiResourceDesc.h"
#include "../Resources/RhiResourceHandles.h"
#include "../RHIAPI.h"

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

class RenderBindingLayout;
class RenderPipeline;
class RayTracingPipeline;
struct TraceRaysDesc;

enum class ERhiBindPoint : std::uint8_t
{
	Graphics,
	Compute,
	RayTracing,
};

class SPARKLE_RHI_API RenderCommandList
{
public:
	virtual ~RenderCommandList() noexcept;
	RenderCommandList(const RenderCommandList&) = delete;
	RenderCommandList& operator=(const RenderCommandList&) = delete;
	RenderCommandList(RenderCommandList&&) = delete;
	RenderCommandList& operator=(RenderCommandList&&) = delete;

	virtual ERhiBackendApi GetBackendApi() const noexcept = 0;
	virtual ERhiQueueType GetQueueType() const noexcept = 0;
	void TrackResource(RhiResourceHandle resource);

	std::span<const RhiResourceHandle> GetTrackedResources() const noexcept { return m_trackedResources; }

	void ResolveTrackedResources(RhiSubmissionToken submissionToken) noexcept;
	void ResetTrackedResources() noexcept;
	virtual NativeGraphicsCommandListHandle GetNativeHandle(const struct RhiNativeInteropRequest& request) const noexcept = 0;
	virtual bool SupportsDiagnosticScopes() const noexcept = 0;
	virtual void BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color = {}) noexcept = 0;
	virtual void EndDiagnosticScope() noexcept = 0;
	virtual void InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color = {}) noexcept = 0;
	virtual void SetPipeline(const RenderPipeline& pipeline) noexcept = 0;
	virtual void SetBindingLayout(ERhiBindPoint bindPoint, const RenderBindingLayout& bindingLayout) noexcept = 0;
	virtual void SetRayTracingPipeline(const RayTracingPipeline& pipeline) noexcept = 0;
	virtual void ResetBoundState() noexcept = 0;
	virtual void BindConstantBuffer(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuVirtualAddress gpuAddress) noexcept = 0;
	virtual void BindShaderResource(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuVirtualAddress gpuAddress) noexcept = 0;
	virtual void BindUnorderedAccess(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuVirtualAddress gpuAddress) noexcept = 0;
	virtual void BindAccelerationStructure(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept = 0;
	virtual void BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableBinding tableBinding) noexcept = 0;
	virtual void BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept = 0;
	virtual void SetPushConstants(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, std::uint32_t num32BitValues, const void* data, std::uint32_t destOffsetIn32BitValues) noexcept = 0;
	virtual void SetPrimitiveTopology(RhiPrimitiveTopology topology) noexcept = 0;
	virtual void BindVertexBuffer(const RhiVertexBufferView& view) noexcept = 0;
	virtual void BindIndexBuffer(const RhiIndexBufferView& view) noexcept = 0;
	virtual void SetRenderTarget(RhiCpuDescriptorHandle renderTarget, const RhiCpuDescriptorHandle* depthStencil = nullptr) noexcept = 0;
	virtual void SetRenderTargets(std::uint32_t renderTargetCount, const RhiCpuDescriptorHandle* renderTargets, const RhiCpuDescriptorHandle* depthStencil = nullptr) noexcept = 0;
	virtual void ClearRenderTarget(RhiCpuDescriptorHandle renderTarget, RhiClearColorView color) noexcept = 0;
	virtual void ClearDepthStencil(RhiCpuDescriptorHandle depthStencil, float depth, std::uint8_t stencil = 0) noexcept = 0;
	virtual void EndRasterPass() noexcept = 0;
	virtual void SetViewport(const RhiViewport& viewport) noexcept = 0;
	virtual void SetScissorRect(const RhiRect& rect) noexcept = 0;

	virtual void DrawIndexedInstanced(
		std::uint32_t indexCountPerInstance,
		std::uint32_t instanceCount,
		std::uint32_t startIndexLocation,
		std::int32_t baseVertexLocation,
		std::uint32_t startInstanceLocation) noexcept = 0;

	virtual void DrawInstanced(std::uint32_t vertexCountPerInstance, std::uint32_t instanceCount, std::uint32_t startVertexLocation, std::uint32_t startInstanceLocation) noexcept = 0;
	virtual void Dispatch(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ) noexcept = 0;
	virtual void TraceRays(const TraceRaysDesc& desc) noexcept = 0;
	virtual void BuildBottomLevelAccelerationStructure(const RhiRayTracingGeometryDesc& geometry, RhiGpuVirtualAddress scratchGpuAddress, RhiGpuVirtualAddress resultGpuAddress) noexcept = 0;

	virtual void BuildTlas(
		RhiGpuVirtualAddress instanceDescsGpuAddress,
		std::uint32_t instanceCount,
		RhiGpuVirtualAddress scratchGpuAddress,
		RhiGpuVirtualAddress resultGpuAddress,
		ERhiTlasBuildMode buildMode = ERhiTlasBuildMode::Build) noexcept = 0;

	virtual void CopyResource(RhiResourceHandle destinationResource, RhiResourceHandle sourceResource) noexcept = 0;
	virtual void AliasResource(RhiResourceHandle beforeResource, RhiResourceHandle afterResource) noexcept = 0;
	virtual void TransitionResource(RhiResourceHandle resource, ResourceState before, ResourceState after) noexcept = 0;
	virtual void UnorderedAccessBarrier(RhiResourceHandle resource) noexcept = 0;

protected:
	RenderCommandList() noexcept = default;

	virtual void OnResourceTrackingStarted(RhiResourceHandle resource) noexcept = 0;
	virtual void OnResourceTrackingFinished(RhiResourceHandle resource, RhiSubmissionToken submissionToken) noexcept = 0;

private:
	std::vector<RhiResourceHandle> m_trackedResources;
};
