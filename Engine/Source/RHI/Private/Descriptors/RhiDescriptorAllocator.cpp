// Creates resource views and the descriptor tables that bind them to shaders.

#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"

#include "RHI/Public/Core/RhiCapabilities.h"
#include "Validation/RhiValidation.h"

#include <vector>

RhiDescriptorAllocator::RhiDescriptorAllocator(const RhiCapabilities& capabilities) noexcept :
	m_capabilities(capabilities)
{
}

RhiDescriptorAllocator::~RhiDescriptorAllocator() noexcept = default;

void RhiDescriptorAllocator::BindGlobalDescriptorState(RhiCommandList&) const noexcept
{
}

void RhiDescriptorAllocator::RefreshRecordingSnapshot() noexcept
{
}

std::unique_ptr<RhiBindingSet> RhiDescriptorAllocator::CreateBindingSet(std::span<const RhiResourceViewHandle> views)
{
	const auto limit = m_capabilities.MaxDescriptorTableEntries;
	const bool bExceedsLimit = limit != 0 && views.size() > limit;
	const bool bInvalidViews = views.empty() || bExceedsLimit;
	if (bInvalidViews)
	{
		return {};
	}

	const auto table = CreateDescriptorTable(views);
	auto bindingSet = table ? std::unique_ptr<RhiBindingSet>(new RhiBindingSet(*this, table)) : nullptr;
	return bindingSet;
}

RhiResourceViewHandle RhiDescriptorAllocator::CreateResourceView(const RhiResourceViewDesc& desc)
{
	const std::uint32_t slot = RhiValidation::IsResourceViewDescUsable(desc) ? m_resourceViewSlots.PrepareAllocation() : RhiDescriptorSlots::InvalidIndex;
	const bool bCreated = slot != RhiDescriptorSlots::InvalidIndex && CreateNativeView(slot, desc);
	const auto resourceView = bCreated ? RhiResourceViewHandle{m_resourceViewSlots.Activate(slot)} : RhiResourceViewHandle{};
	return resourceView;
}

void RhiDescriptorAllocator::ReleaseResourceView(RhiResourceViewHandle view) noexcept
{
	m_resourceViewSlots.Retire(view.Value);
}

RhiDescriptorTableHandle RhiDescriptorAllocator::CreateDescriptorTable(std::span<const RhiResourceViewHandle> views)
{
	std::vector<std::uint32_t> viewSlots;
	const auto viewCount = views.size();
	viewSlots.reserve(viewCount);
	for (const RhiResourceViewHandle view : views)
	{
		const std::uint32_t viewSlot = m_resourceViewSlots.Find(view.Value);
		const bool bIsInvalidIndex = viewSlot == RhiDescriptorSlots::InvalidIndex;
		if (bIsInvalidIndex)
		{
			return {};
		}

		viewSlots.push_back(viewSlot);
	}

	const std::uint32_t slot = m_descriptorTableSlots.PrepareAllocation();
	const bool bCreated = slot != RhiDescriptorSlots::InvalidIndex && CreateNativeTable(slot, viewSlots);
	const auto descriptorTable = bCreated ? RhiDescriptorTableHandle{m_descriptorTableSlots.Activate(slot)} : RhiDescriptorTableHandle{};
	return descriptorTable;
}

void RhiDescriptorAllocator::ReleaseDescriptorTable(RhiDescriptorTableHandle table) noexcept
{
	m_descriptorTableSlots.Retire(table.Value);
}

void RhiDescriptorAllocator::BeginFrame(std::uint32_t frameIndex) noexcept
{
	for (const std::uint32_t slot : m_descriptorTableSlots.GetRetired(frameIndex))
	{
		DestroyNativeTable(slot);
	}

	for (const std::uint32_t slot : m_resourceViewSlots.GetRetired(frameIndex))
	{
		DestroyNativeView(slot);
	}

	m_descriptorTableSlots.BeginFrame(frameIndex);
	m_resourceViewSlots.BeginFrame(frameIndex);
}
