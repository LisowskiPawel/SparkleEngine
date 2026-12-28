// Records one command list: checks what every backend requires, keeps the resources it uses alive, and hands the rest to the backend.

#include "RHI/Public/Commands/RhiCommandList.h"

#include "Commands/RecordingUploadAllocator.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Memory/GpuMemoryAllocator.h"
#include "Validation/RhiValidation.h"

#include <algorithm>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_commandListLogger, "RHI.CommandList");

RhiCommandList::RhiCommandList(RhiQueueType queueType, GpuMemoryAllocator& memoryAllocator, RecordingUploadAllocator& uploads) noexcept :
	m_queueType(queueType),
	m_memoryAllocator(memoryAllocator),
	m_uploads(uploads)
{
}

RhiCommandList::~RhiCommandList() noexcept = default;

void RhiCommandList::TrackResource(RhiResourceHandle resource)
{
	const bool bSkipTracking = !resource || TracksResource(resource);
	if (bSkipTracking)
	{
		return;
	}

	auto& use = m_trackedResources.emplace_back(resource);
	const bool bRecordingOnCoordinator = IsCoordinatorRecording();
	use.Lifetime = m_memoryAllocator.RetainRecordingResource(resource, bRecordingOnCoordinator);
}

void RhiCommandList::TrackRequiredResource(RhiResourceHandle resource) noexcept
{
	const bool bHasResource = static_cast<bool>(resource);
	if (!bHasResource)
	{
		Diagnostics::Fatal(g_commandListLogger, __FILE__, __LINE__, "A recorded command was given no resource.");
	}

	TrackResource(resource);
}

bool RhiCommandList::TracksResource(RhiResourceHandle resource) const noexcept
{
	const bool bTracksResource = std::ranges::any_of(
		m_trackedResources,
		[resource](const ResourceUse& use)
		{
			const bool bMatches = use.Resource.Value == resource.Value;
			return bMatches;
		});
	return bTracksResource;
}

void RhiCommandList::ResolveTrackedResources(RhiSubmissionToken submissionToken) noexcept
{
	for (const auto& use : m_trackedResources)
	{
		const bool bHasLifetime = use.Lifetime != nullptr;
		if (bHasLifetime)
		{
			use.Lifetime->Release(submissionToken);
		}
	}

	m_trackedResources.clear();
}

void RhiCommandList::ResetTrackedResources() noexcept
{
	ResolveTrackedResources({});
}

void RhiCommandList::ResetBoundState() noexcept
{
	m_boundRayTracingPipeline = nullptr;
}

void RhiCommandList::SetRayTracingPipeline(const RhiRayTracingPipeline& pipeline) noexcept
{
	RecordRayTracingPipeline(pipeline);
	m_boundRayTracingPipeline = &pipeline;
}

bool RhiCommandList::BindConstantBuffer(RhiBindPoint bindPoint, std::uint32_t bindingIndex, const void* data, std::uint32_t sizeInBytes) noexcept
{
	const bool bEmptyData = data == nullptr || sizeInBytes == 0;
	if (bEmptyData)
	{
		return false;
	}

	const std::span<const std::byte> bytes(static_cast<const std::byte*>(data), sizeInBytes);
	const RecordingUploadAllocator::Upload upload = m_uploads.AllocateAndCopy(bytes);
	const bool bBindConstantBuffer = RecordConstantBuffer(bindPoint, bindingIndex, upload.Page, upload.OffsetInBytes, sizeInBytes);
	return bBindConstantBuffer;
}

void RhiCommandList::BindVertexBuffer(const RhiVertexBufferView& view) noexcept
{
	TrackRequiredResource(view.Resource);
	RecordVertexBuffer(view);
}

void RhiCommandList::BindIndexBuffer(const RhiIndexBufferView& view) noexcept
{
	TrackRequiredResource(view.Resource);
	RecordIndexBuffer(view);
}

void RhiCommandList::TraceRays(const RhiTraceRaysDesc& desc) noexcept
{
	RhiValidation::ValidateTraceRaysDesc(desc, m_queueType, m_boundRayTracingPipeline);
	const RhiResourceHandle shaderTable = desc.ShaderTable->GetResource();
	TrackRequiredResource(shaderTable);
	RecordTraceRays(desc);
}

void RhiCommandList::BuildBlas(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept
{
	const bool bIsRayTracingGeometryDescUsable = RhiValidation::IsRayTracingGeometryDescUsable(geometry);
	if (!bIsRayTracingGeometryDescUsable)
	{
		Diagnostics::Fatal(g_commandListLogger, __FILE__, __LINE__, "A bottom-level build was given unusable geometry.");
	}

	TrackRequiredResource(geometry.VertexBuffer.Resource);
	TrackRequiredResource(geometry.IndexBuffer.Resource);
	TrackRequiredResource(scratch);
	TrackRequiredResource(destination);
	RecordBlasBuild(geometry, scratch, destination);
}

void RhiCommandList::BuildTlas(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, RhiTlasBuildMode buildMode) noexcept
{
	TrackRequiredResource(instances);
	TrackRequiredResource(scratch);
	TrackRequiredResource(destination);
	RecordTlasBuild(instances, instanceCount, scratch, destination, buildMode);
}

void RhiCommandList::CopyResource(RhiResourceHandle destinationResource, RhiResourceHandle sourceResource) noexcept
{
	TrackRequiredResource(destinationResource);
	TrackRequiredResource(sourceResource);
	RecordCopy(destinationResource, sourceResource);
}

void RhiCommandList::CopyTextureToBuffer(RhiResourceHandle destinationBuffer, RhiResourceHandle sourceTexture, const RhiTextureBufferLayout& layout) noexcept
{
	TrackRequiredResource(destinationBuffer);
	TrackRequiredResource(sourceTexture);
	RecordTextureToBufferCopy(destinationBuffer, sourceTexture, layout);
}

void RhiCommandList::TransitionResource(RhiResourceHandle resource, RhiResourceState before, RhiResourceState after) noexcept
{
	const bool bBeforeDiffers = before != after;
	if (bBeforeDiffers)
	{
		TrackRequiredResource(resource);
		RecordTransition(resource, before, after);
	}
}

void RhiCommandList::UnorderedAccessBarrier(RhiResourceHandle resource) noexcept
{
	TrackRequiredResource(resource);
	RecordUnorderedAccessBarrier(resource);
}
