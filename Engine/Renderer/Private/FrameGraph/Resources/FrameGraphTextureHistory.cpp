#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Core/RhiCapabilities.h"

#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Memory/RhiMemoryTypes.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <algorithm>
#include <string>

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

FrameGraphTextureHistory FrameGraph::CreateTextureHistory(const FrameGraphTextureDesc& desc)
{
	for (const TextureHistoryRecord& history : m_textureHistories)
	{
		if (history.desc.name == desc.name)
		{
			assert(history.desc == desc);
			return history.handles;
		}
	}

	const bool bDepthStencil = desc.kind == FrameGraphTextureKind::DepthStencil;
	const auto reserveSlot = [&](std::string_view prefix)
	{
		FrameGraphTextureDesc slotDesc = desc;
		slotDesc.name = std::string(prefix) + desc.name + "History";
		const auto kind = bDepthStencil ? FrameGraphResourceKind::DepthStencil : FrameGraphResourceKind::ColorRenderTarget;
		return FrameGraphTextureHandle{m_resourceRegistry.RegisterTexture(slotDesc, kind, FrameGraphResourceOwnership::External, ResourceState::Undefined)};
	};
	const FrameGraphTextureHistory handles{.Previous = reserveSlot("Previous"), .Current = reserveSlot("Current")};
	const RhiTextureResourceDesc resourceDesc{.Width = desc.width, .Height = desc.height, .Format = desc.format, .SampleCount = desc.sampleCount, .bAllowDepthStencil = bDepthStencil};
	m_textureHistories.push_back(TextureHistoryRecord{.handles = handles, .desc = desc, .resourceDesc = resourceDesc});
	return handles;
}

void FrameGraph::InvalidateTextureHistory(FrameGraphTextureHistory history) noexcept
{
	const auto record = std::ranges::find(m_textureHistories, history, &TextureHistoryRecord::handles);
	if (record != m_textureHistories.end())
	{
		++record->generation;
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
	const auto bindSlot = [this, &resourceService](FrameGraphTextureHandle handle, const TextureHistorySlot& slot)
	{
		m_resourceRegistry.SetBoundaryStates(handle, slot.state, ResourceState::ShaderResource);
		BindImportedResource(m_resourceRegistry.GetResource(handle), resourceService.GetResourceHandle(slot.resource), slot.state);
	};

	for (TextureHistoryRecord& history : m_textureHistories)
	{
		const DeclaredResourceUse& previous = resourceUses[history.handles.Previous.index];
		const DeclaredResourceUse& current = resourceUses[history.handles.Current.index];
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
			ReleaseResourceViews(history.handles.Previous);
			ReleaseResourceViews(history.handles.Current);
			history.ReleaseSlots(resourceService);
			++history.generation;
		}
		history.resourceDesc = required;

		const std::wstring resourceName = std::wstring(history.desc.name.begin(), history.desc.name.end()) + L"History";
		for (TextureHistorySlot& slot : std::span{history.slots}.first(slotCount))
		{
			if (!slot.resource)
			{
				slot.resource = resourceService.CreateTextureResource(required, ResourceState::Undefined, RhiMemoryCategory::Texture, RhiMemoryResidencyClass::DeviceLocal, resourceName);
			}
		}
		bindSlot(history.handles.Previous, history.slots[m_preparedHistoryPrevious]);
		bindSlot(history.handles.Current, history.slots[m_preparedHistoryCurrent]);
	}
}

void FrameGraph::CommitTextureHistories() noexcept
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
