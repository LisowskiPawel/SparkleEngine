#include "RHI/Public/Commands/RhiCommandList.h"
#include "Memory/RhiRecordingResourceLifetime.h"

#include <algorithm>

RhiCommandList::RhiCommandList(ERhiQueueType queueType) noexcept :
	m_queueType(queueType)
{
}

RhiCommandList::~RhiCommandList() noexcept = default;

void RhiCommandList::TrackResource(RhiResourceHandle resource)
{
	if (!resource || TracksResource(resource))
	{
		return;
	}

	auto& use = m_trackedResources.emplace_back(resource);
	use.Lifetime = RetainResource(resource);
}

bool RhiCommandList::TracksResource(RhiResourceHandle resource) const noexcept
{
	return std::ranges::any_of(m_trackedResources, [resource](const ResourceUse& use) { return use.Resource.Value == resource.Value; });
}

void RhiCommandList::ResolveTrackedResources(RhiSubmissionToken submissionToken) noexcept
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

void RhiCommandList::ResetTrackedResources() noexcept
{
	ResolveTrackedResources({});
}
