#include "RHI/Public/Commands/RenderCommandList.h"
#include "Memory/RhiRecordingResourceLifetime.h"

#include <algorithm>

RenderCommandList::RenderCommandList(ERhiQueueType queueType) noexcept :
	m_queueType(queueType)
{
}

RenderCommandList::~RenderCommandList() noexcept = default;

void RenderCommandList::TrackResource(RhiResourceHandle resource)
{
	if (!resource || TracksResource(resource))
	{
		return;
	}

	auto& use = m_trackedResources.emplace_back(resource);
	use.Lifetime = RetainResource(resource);
}

bool RenderCommandList::TracksResource(RhiResourceHandle resource) const noexcept
{
	return std::ranges::any_of(m_trackedResources, [resource](const ResourceUse& use) { return use.Resource.Value == resource.Value; });
}

void RenderCommandList::ResolveTrackedResources(RhiSubmissionToken submissionToken) noexcept
{
	for (const auto& use : m_trackedResources)
	{
		if (use.Lifetime != nullptr)
		{
			use.Lifetime->Release(submissionToken);
		}
	}
	m_trackedResources.clear();
}

void RenderCommandList::ResetTrackedResources() noexcept
{
	ResolveTrackedResources({});
}
