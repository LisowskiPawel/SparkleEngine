#include "RHI/Public/Descriptors/RhiDescriptorService.h"

#include "RHI/Public/Core/RhiCapabilities.h"

RhiDescriptorService::RhiDescriptorService(const RhiCapabilities& capabilities) noexcept :
	m_capabilities(capabilities)
{
}

RhiDescriptorService::~RhiDescriptorService() noexcept = default;

std::unique_ptr<RenderBindingSet> RhiDescriptorService::CreateBindingSet(std::span<const RhiResourceViewHandle> views)
{
	const auto limit = m_capabilities.MaxDescriptorTableEntries;
	const bool bExceedsLimit = limit != 0 && views.size() > limit;
	if (views.empty() || bExceedsLimit)
	{
		return {};
	}
	const auto table = CreateDescriptorTable(views);
	return table ? std::unique_ptr<RenderBindingSet>(new RenderBindingSet(*this, table)) : nullptr;
}
