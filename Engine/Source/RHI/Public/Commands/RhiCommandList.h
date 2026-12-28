// Records one command list: checks what every backend requires, keeps the resources it uses alive, and hands the rest to the backend.

#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Commands/RhiCommandRecordingLease.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

class GpuMemoryAllocator;
class RecordingUploadAllocator;
class RhiRecordingResourceLifetime;
struct GpuAllocationRecord;
class RhiBindingLayout;
class RhiPipeline;
class RhiRayTracingPipeline;
struct RhiTraceRaysDesc;

enum class RhiBindPoint : std::uint8_t
{
	Graphics,
	Compute,
	RayTracing,
};

struct RhiDiagnosticLabelColor
{
	std::uint8_t Red = 255;
	std::uint8_t Green = 255;
	std::uint8_t Blue = 255;
	std::uint8_t Alpha = 255;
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

// How the rows of a texture lie in a buffer.
struct RhiTextureBufferLayout final
{
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;

	// A multiple of the bytes per texel and of the capability TextureRowPitchAlignment.
	std::uint32_t RowPitchInBytes = 0;
	PixelFormat Format = PixelFormat::Unknown;
};

class SPARKLE_RHI_API RhiCommandList
{
public:
	virtual ~RhiCommandList() noexcept;
	RhiCommandList(const RhiCommandList&) = delete;
	RhiCommandList& operator=(const RhiCommandList&) = delete;
	RhiCommandList(RhiCommandList&&) = delete;
	RhiCommandList& operator=(RhiCommandList&&) = delete;

	virtual RhiBackendApi GetBackendApi() const noexcept = 0;

	RhiQueueType GetQueueType() const noexcept { return m_queueType; }

	bool IsCoordinatorRecording() const noexcept
	{
		const bool bCoordinatorRecording = m_recordingOwner == RhiCommandRecordingOwner::Coordinator;
		return bCoordinatorRecording;
	}

	void TrackResource(RhiResourceHandle resource);
	virtual NativeGraphicsCommandListHandle GetNativeHandle() const noexcept = 0;

	virtual bool SupportsDiagnosticScopes() const noexcept = 0;
	virtual void BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color = {}) noexcept = 0;
	virtual void EndDiagnosticScope() noexcept = 0;
	virtual void InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color = {}) noexcept = 0;

	virtual void SetPipeline(const RhiPipeline& pipeline) noexcept = 0;
	virtual void SetBindingLayout(RhiBindPoint bindPoint, const RhiBindingLayout& bindingLayout) noexcept = 0;
	void SetRayTracingPipeline(const RhiRayTracingPipeline& pipeline) noexcept;
	virtual void ResetBoundState() noexcept;

	// Copies the data; false when there is none or the bound layout has no constant buffer at that index.
	bool BindConstantBuffer(RhiBindPoint bindPoint, std::uint32_t bindingIndex, const void* data, std::uint32_t sizeInBytes) noexcept;
	virtual void BindAccelerationStructure(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept = 0;
	virtual void BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableHandle tableBinding) noexcept = 0;
	virtual void BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept = 0;

	void BindVertexBuffer(const RhiVertexBufferView& view) noexcept;
	void BindIndexBuffer(const RhiIndexBufferView& view) noexcept;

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

	virtual void Dispatch(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ) noexcept = 0;
	void TraceRays(const RhiTraceRaysDesc& desc) noexcept;
	void BuildBlas(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept;

	void BuildTlas(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, RhiTlasBuildMode buildMode = RhiTlasBuildMode::Build) noexcept;

	void CopyResource(RhiResourceHandle destinationResource, RhiResourceHandle sourceResource) noexcept;

	// Copies the first subresource of a color texture, which must be in the copy-source state.
	void CopyTextureToBuffer(RhiResourceHandle destinationBuffer, RhiResourceHandle sourceTexture, const RhiTextureBufferLayout& layout) noexcept;
	void TransitionResource(RhiResourceHandle resource, RhiResourceState before, RhiResourceState after) noexcept;
	void UnorderedAccessBarrier(RhiResourceHandle resource) noexcept;

protected:
	RhiCommandList(RhiQueueType queueType, GpuMemoryAllocator& memoryAllocator, RecordingUploadAllocator& uploads) noexcept;

	void ResetTrackedResources() noexcept;

	const RhiQueueType m_queueType;

private:
	// The backend half of each public function: the arguments have been checked and the resources are tracked.
	virtual void RecordRayTracingPipeline(const RhiRayTracingPipeline& pipeline) noexcept = 0;
	virtual bool RecordConstantBuffer(RhiBindPoint bindPoint, std::uint32_t bindingIndex, const GpuAllocationRecord& page, std::uint64_t offsetInBytes, std::uint32_t sizeInBytes) noexcept = 0;
	virtual void RecordVertexBuffer(const RhiVertexBufferView& view) noexcept = 0;
	virtual void RecordIndexBuffer(const RhiIndexBufferView& view) noexcept = 0;

	virtual void RecordTraceRays(const RhiTraceRaysDesc& desc) noexcept = 0;
	virtual void RecordBlasBuild(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept = 0;
	virtual void RecordTlasBuild(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, RhiTlasBuildMode buildMode) noexcept = 0;

	virtual void RecordCopy(RhiResourceHandle destination, RhiResourceHandle source) noexcept = 0;
	virtual void RecordTextureToBufferCopy(RhiResourceHandle destinationBuffer, RhiResourceHandle sourceTexture, const RhiTextureBufferLayout& layout) noexcept = 0;

	virtual void RecordTransition(RhiResourceHandle resource, RhiResourceState before, RhiResourceState after) noexcept = 0;
	virtual void RecordUnorderedAccessBarrier(RhiResourceHandle resource) noexcept = 0;

	void TrackRequiredResource(RhiResourceHandle resource) noexcept;

	friend class CommandRecordingContext;
	friend class CommandRecordingSlot;

	bool TracksResource(RhiResourceHandle resource) const noexcept;
	void ResolveTrackedResources(RhiSubmissionToken submissionToken) noexcept;

	struct ResourceUse final
	{
		RhiResourceHandle Resource;
		RhiRecordingResourceLifetime* Lifetime = nullptr;
	};

	GpuMemoryAllocator& m_memoryAllocator;
	RecordingUploadAllocator& m_uploads;
	const RhiRayTracingPipeline* m_boundRayTracingPipeline = nullptr;
	std::vector<ResourceUse> m_trackedResources;
	RhiCommandRecordingOwner m_recordingOwner = RhiCommandRecordingOwner::Coordinator;
};
