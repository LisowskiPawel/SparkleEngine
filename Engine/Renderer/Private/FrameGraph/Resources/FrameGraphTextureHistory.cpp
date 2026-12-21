#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Core/RhiCapabilities.h"

#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Memory/RhiMemoryTypes.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <algorithm>
#include <string>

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
	FrameGraphTextureDesc slotDesc = desc;
	slotDesc.name = "Previous" + desc.name + "History";
	const FrameGraphTextureHandle previous = ReservePersistentTexture(slotDesc, ResourceState::Undefined);
	slotDesc.name = "Current" + desc.name + "History";
	const FrameGraphTextureHandle current = ReservePersistentTexture(slotDesc, ResourceState::Undefined);
	const FrameGraphTextureHistory handles{.Previous = previous, .Current = current};
	const FrameGraphTextureDesc& resolved = m_resourceRegistry.GetMetadata(current.GetResourceHandle()).textureDesc;
	const RhiTextureResourceDesc resourceDesc{
		.Width = resolved.width, .Height = resolved.height, .Format = resolved.format, .SampleCount = resolved.sampleCount,
		.bAllowDepthStencil = desc.kind == FrameGraphTextureKind::DepthStencil
	};
	m_textureHistories.push_back(TextureHistoryRecord{.handles = handles, .desc = desc, .resourceDesc = resourceDesc});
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

std::uint32_t FrameGraph::GetTextureHistorySlotCount() const noexcept
{
	return (std::max)(2u, m_renderHardwareInterface.GetCapabilities().MaximumFramesInFlight);
}

void FrameGraph::PrepareTextureHistories(std::span<const DeclaredResourceUse> resourceUses)
{
	const std::uint32_t slotCount = GetTextureHistorySlotCount();
	m_preparedHistoryCurrent = static_cast<std::uint32_t>(m_historyFrameIndex % slotCount);
	m_preparedHistoryPrevious = (m_preparedHistoryCurrent + slotCount - 1u) % slotCount;
	RhiResourceService& resourceService = m_renderHardwareInterface.GetResourceService();
	const auto bindSlot = [this](FrameGraphTextureHandle handle, const TextureHistorySlot& slot, std::uint64_t generation)
	{
		const auto resource = handle.GetResourceHandle();
		m_resourceRegistry.SetBoundaryStates(resource, slot.state, ResourceState::ShaderResource);
		BindPersistentTexture(handle, slot.resource, slot.state);
		m_resourceRegistry.SetExternalContentsProduced(resource, slot.generation == generation);
	};

	for (TextureHistoryRecord& history : m_textureHistories)
	{
		const auto previousHandle = history.handles.Previous.GetResourceHandle();
		const auto currentHandle = history.handles.Current.GetResourceHandle();
		const DeclaredResourceUse& previous = resourceUses[previousHandle.index];
		const DeclaredResourceUse& current = resourceUses[currentHandle.index];
		history.bUsedThisFrame = previous.bUsed || current.bUsed;
		history.bWrittenThisFrame = current.bWritten;
		if (!history.bUsedThisFrame)
		{
			continue;
		}

		RhiTextureResourceDesc required = history.resourceDesc;
		required.bAllowRenderTarget |= previous.Views.bRenderTarget || current.Views.bRenderTarget;
		required.bAllowDepthStencil |= previous.bDepthWrite || current.bDepthWrite;
		required.bAllowUnorderedAccess |= previous.Views.bUnorderedAccess || current.Views.bUnorderedAccess;
		if (required != history.resourceDesc && history.slots.front().resource)
		{
			ReleaseExternalResourceViews(previousHandle);
			ReleaseExternalResourceViews(currentHandle);
			history.ReleaseSlots(resourceService);
			history.Invalidate();
		}
		history.resourceDesc = required;

		std::wstring resourceName;
		for (TextureHistorySlot& slot : std::span{history.slots}.first(slotCount))
		{
			if (!slot.resource)
			{
				if (resourceName.empty())
				{
					resourceName.assign(history.desc.name.begin(), history.desc.name.end());
					resourceName.append(L"History");
				}
				slot.resource = resourceService.CreateTextureResource(
					required,
					ResourceState::Undefined,
					RhiMemoryCategory::Texture,
					RhiMemoryResidencyClass::DeviceLocal,
					resourceName);
			}
		}
		bindSlot(history.handles.Previous, history.slots[m_preparedHistoryPrevious], history.generation);
		bindSlot(history.handles.Current, history.slots[m_preparedHistoryCurrent], history.generation);
	}
}

void FrameGraph::CommitTextureHistories() const noexcept
{
	for (TextureHistoryRecord& history : m_textureHistories)
	{
		if (!history.bUsedThisFrame)
		{
			continue;
		}

		history.slots[m_preparedHistoryPrevious].state = ResourceState::ShaderResource;
		TextureHistorySlot& current = history.slots[m_preparedHistoryCurrent];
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

	const std::uint32_t count = GetTextureHistorySlotCount();
	const std::uint32_t previousIndex = static_cast<std::uint32_t>((m_historyFrameIndex + count - 1u) % count);
	const TextureHistorySlot& previous = history->slots[previousIndex];
	return previous.resource && previous.generation == history->generation;
}
