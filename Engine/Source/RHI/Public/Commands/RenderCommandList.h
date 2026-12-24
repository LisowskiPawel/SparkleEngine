#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Commands/RhiCommandRecordingLease.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Diagnostics/RhiDiagnostics.h"
#include "RHI/Public/Interop/ResourceState.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/RayTracing/RhiTlasDesc.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

class RhiRecordingResourceLifetime;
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

struct RhiRasterColorAttachment final
{
	RhiCpuDescriptorHandle View;
	PixelFormat Format = PixelFormat::Unknown;
	std::optional<RhiClearColorView> Clear;
};

struct RhiRasterDepthStencilAttachment final
{
	RhiCpuDescriptorHandle View;
	PixelFormat Format = PixelFormat::Unknown;
	std::optional<float> ClearDepth;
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

	ERhiQueueType GetQueueType() const noexcept { return m_queueType; }

	bool IsCoordinatorRecording() const noexcept { return m_recordingOwner == RhiCommandRecordingOwner::Coordinator; }

	void TrackResource(RhiResourceHandle resource);

	bool TracksResource(RhiResourceHandle resource) const noexcept;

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
	virtual bool BindConstantBuffer(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, const void* data, std::uint32_t sizeInBytes) = 0;
	virtual void BindAccelerationStructure(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept = 0;
	virtual void BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableHandle tableBinding) noexcept = 0;
	virtual void BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept = 0;
	virtual void SetPushConstants(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, std::uint32_t num32BitValues, const void* data, std::uint32_t destOffsetIn32BitValues) noexcept = 0;
	virtual void BindVertexBuffer(const RhiVertexBufferView& view) noexcept = 0;
	virtual void BindIndexBuffer(const RhiIndexBufferView& view) noexcept = 0;
	virtual void BeginRasterPass(std::span<const RhiRasterColorAttachment> colors, const RhiRasterDepthStencilAttachment& depthStencil = {}) noexcept = 0;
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
	virtual void BuildBottomLevelAccelerationStructure(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept = 0;

	virtual void BuildTlas(
		RhiResourceHandle instances,
		std::uint32_t instanceCount,
		RhiResourceHandle scratch,
		RhiResourceHandle destination,
		ERhiTlasBuildMode buildMode = ERhiTlasBuildMode::Build) noexcept = 0;

	virtual void CopyResource(RhiResourceHandle destinationResource, RhiResourceHandle sourceResource) noexcept = 0;
	virtual void AliasResource(RhiResourceHandle beforeResource, RhiResourceHandle afterResource) noexcept = 0;
	virtual void TransitionResource(RhiResourceHandle resource, ResourceState before, ResourceState after) noexcept = 0;
	virtual void UnorderedAccessBarrier(RhiResourceHandle resource) noexcept = 0;

protected:
	explicit RenderCommandList(ERhiQueueType queueType) noexcept;

	virtual RhiRecordingResourceLifetime* RetainResource(RhiResourceHandle resource) noexcept = 0;

	const ERhiQueueType m_queueType;

private:
	friend class CommandRecordingContext;

	struct ResourceUse final
	{
		RhiResourceHandle Resource;
		RhiRecordingResourceLifetime* Lifetime = nullptr;
	};

	std::vector<ResourceUse> m_trackedResources;
	RhiCommandRecordingOwner m_recordingOwner = RhiCommandRecordingOwner::Coordinator;
};
