#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Core/RhiCapabilities.h"

#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Memory/RhiMemoryTypes.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <algorithm>
#include <string>

static std::wstring BuildHistoryResourceName(std::string_view name)
{
	std::wstring result(name.begin(), name.end());
	result.append(L"History");
	return result;
}

void FrameGraph::TextureHistoryRecord::Invalidate() noexcept
{
	++generation;
	if (generation == 0u)
	{
		++generation;
	}
}

void FrameGraph::TextureHistoryRecord::ReleaseSlots(RhiResourceService& resourceService) noexcept
{
	for (TextureHistorySlot& slot : slots)
	{
		if (slot.resource)
		{
			resourceService.ReleaseOwnedResource(slot.resource);
		}
		slot = {};
	}
}

FrameGraphTextureHistory FrameGraph::CreateTextureHistory(const FrameGraphTextureDesc& desc) noexcept
{
	for (const TextureHistoryRecord& history : m_textureHistories)
	{
		if (history.desc.name == desc.name)
		{
			assert(
				history.desc.width == desc.width && history.desc.height == desc.height && history.desc.format == desc.format && history.desc.kind == desc.kind
				&& history.desc.sampleCount == desc.sampleCount);

			return history.handles;
		}
	}
	FrameGraphTextureDesc previousDesc = desc;
	previousDesc.name = "Previous" + desc.name + "History";
	FrameGraphTextureDesc currentDesc = desc;
	currentDesc.name = "Current" + desc.name + "History";

	const FrameGraphTextureHandle previous = ReservePersistentTexture(previousDesc, ResourceState::Undefined);
	const FrameGraphTextureHandle current = ReservePersistentTexture(currentDesc, ResourceState::Undefined);
	const FrameGraphTextureHistory handles{.Previous = previous, .Current = current};
	m_textureHistories.push_back(TextureHistoryRecord{.handles = handles, .desc = desc});
	return handles;
}

void FrameGraph::InvalidateTextureHistory(FrameGraphTextureHistory history) noexcept
{
	const auto record = std::ranges::find(m_textureHistories, history, &TextureHistoryRecord::handles);
	if (record != m_textureHistories.end())
	{
		record->Invalidate();
	}
}

void FrameGraph::PrepareTextureHistories(std::span<const DeclaredResourceUse> resourceUses)
{
	RhiResourceService& resourceService = m_renderHardwareInterface.GetResourceService();
	const std::uint32_t historyResourceCount = (std::max)(2u, m_renderHardwareInterface.GetCapabilities().MaximumFramesInFlight);
	for (TextureHistoryRecord& history : m_textureHistories)
	{
		const auto& previous = resourceUses[history.handles.Previous.GetResourceHandle().index];
		const auto& current = resourceUses[history.handles.Current.GetResourceHandle().index];
		PrepareTextureHistory(history, previous, current, historyResourceCount, resourceService);
	}
}

void FrameGraph::PrepareTextureHistory(
	TextureHistoryRecord& history,
	const DeclaredResourceUse& previous,
	const DeclaredResourceUse& current,
	std::uint32_t historyResourceCount,
	RhiResourceService& resourceService)
{
	history.bUsedThisFrame = previous.bUsed || current.bUsed;
	history.bWrittenThisFrame = current.bWritten;
	if (!history.bUsedThisFrame)
	{
		return;
	}
	const bool bRequiresRenderTarget = previous.Views.bRenderTarget || current.Views.bRenderTarget;
	const bool bRequiresDepthStencil = history.desc.kind == FrameGraphTextureKind::DepthStencil || previous.bDepthWrite || current.bDepthWrite;
	const bool bRequiresUnorderedAccess = previous.Views.bUnorderedAccess || current.Views.bUnorderedAccess;

	const bool bRequiresRecreationRenderTarget = bRequiresRenderTarget && !history.bAllowRenderTarget;
	const bool bRequiresRecreationDepthStencil = bRequiresDepthStencil && !history.bAllowDepthStencil;
	const bool bAttachmentShapeChanged = bRequiresRecreationRenderTarget || bRequiresRecreationDepthStencil;
	const bool bRequiresRecreationUnorderedAccess = bRequiresUnorderedAccess && !history.bAllowUnorderedAccess;
	const bool bRequiresRecreation = bAttachmentShapeChanged || bRequiresRecreationUnorderedAccess;

	if (bRequiresRecreation && history.slots.front().resource)
	{
		ReleaseExternalResourceViews(history.handles.Previous.GetResourceHandle());
		ReleaseExternalResourceViews(history.handles.Current.GetResourceHandle());
		history.ReleaseSlots(resourceService);
		history.Invalidate();
	}
	history.bAllowRenderTarget = history.bAllowRenderTarget || bRequiresRenderTarget;
	history.bAllowDepthStencil = history.bAllowDepthStencil || bRequiresDepthStencil;
	history.bAllowUnorderedAccess = history.bAllowUnorderedAccess || bRequiresUnorderedAccess;

	AllocateTextureHistoryResources(history, historyResourceCount, resourceService);
	BindTextureHistory(history, historyResourceCount);
}

void FrameGraph::AllocateTextureHistoryResources(TextureHistoryRecord& history, std::uint32_t historyResourceCount, RhiResourceService& resourceService)
{
	const FrameGraphTextureDesc& resolvedDesc = m_resourceRegistry.GetMetadata(history.handles.Current.GetResourceHandle()).textureDesc;
	for (std::uint32_t historyIndex = 0; historyIndex < historyResourceCount; ++historyIndex)
	{
		RhiOwnedResourceHandle& resource = history.slots[historyIndex].resource;
		if (!resource)
		{
			resource = resourceService.CreateTextureResource(
				RhiTextureResourceDesc{
					.Width = resolvedDesc.width,
					.Height = resolvedDesc.height,
					.Format = resolvedDesc.format,
					.MipLevels = 1u,
					.SampleCount = resolvedDesc.sampleCount,
					.bAllowRenderTarget = history.bAllowRenderTarget,
					.bAllowDepthStencil = history.bAllowDepthStencil,
					.bAllowUnorderedAccess = history.bAllowUnorderedAccess
				},
				ResourceState::Undefined,
				RhiMemoryCategory::Texture,
				RhiMemoryResidencyClass::DeviceLocal,
				BuildHistoryResourceName(history.desc.name));
		}
	}
}

void FrameGraph::BindTextureHistory(TextureHistoryRecord& history, std::uint32_t historyResourceCount)
{
	history.currentIndex = static_cast<std::uint32_t>(m_historyFrameIndex % historyResourceCount);
	history.previousIndex = (history.currentIndex + historyResourceCount - 1u) % historyResourceCount;
	const auto bindSlot = [this, generation = history.generation](FrameGraphTextureHandle handle, const TextureHistorySlot& slot)
	{
		const auto resource = handle.GetResourceHandle();
		m_resourceRegistry.SetBoundaryStates(resource, slot.state, ResourceState::ShaderResource);
		BindPersistentTexture(handle, slot.resource, slot.state);
		m_resourceRegistry.SetExternalContentsProduced(resource, slot.generation == generation);
	};
	bindSlot(history.handles.Previous, history.slots[history.previousIndex]);
	bindSlot(history.handles.Current, history.slots[history.currentIndex]);
}

void FrameGraph::CommitTextureHistories() const noexcept
{
	for (TextureHistoryRecord& history : m_textureHistories)
	{
		if (!history.bUsedThisFrame)
		{
			continue;
		}

		history.slots[history.previousIndex].state = ResourceState::ShaderResource;
		TextureHistorySlot& current = history.slots[history.currentIndex];
		current.state = ResourceState::ShaderResource;
		if (history.bWrittenThisFrame)
		{
			current.generation = history.generation;
		}
	}
	++m_historyFrameIndex;
}

void FrameGraph::ReleaseTextureHistories() noexcept
{
	RhiResourceService& resourceService = m_renderHardwareInterface.GetResourceService();
	for (TextureHistoryRecord& history : m_textureHistories)
	{
		history.ReleaseSlots(resourceService);
	}
	m_textureHistories.clear();
}

bool FrameGraph::IsTextureHistoryValid(FrameGraphTextureHistory handles) const noexcept
{
	const auto history = std::ranges::find(m_textureHistories, handles, &TextureHistoryRecord::handles);
	if (history == m_textureHistories.end())
	{
		return false;
	}

	const std::uint32_t count = (std::max)(2u, m_renderHardwareInterface.GetCapabilities().MaximumFramesInFlight);
	const std::uint32_t previousIndex = static_cast<std::uint32_t>((m_historyFrameIndex + count - 1u) % count);
	const TextureHistorySlot& previous = history->slots[previousIndex];
	return previous.resource && previous.generation == history->generation;
}
