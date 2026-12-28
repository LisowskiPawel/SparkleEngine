// Keeps GPU textures and buffers alive between frames and hands one out by description to whoever needs it next.

#include "FrameGraph/Resources/TransientResourcePool.h"

#include <memory>

TransientResourcePool::TransientResourcePool(DynamicRhi& dynamicRhi) noexcept :
	m_dynamicRhi(dynamicRhi)
{
}

PooledResourceRef TransientResourcePool::Acquire(const PooledResourceDesc& desc, std::string_view name)
{
	for (Element& element : m_elements)
	{
		// The pool holds the only reference to a free resource.
		const bool bCanReuse = element.Resource.use_count() == 1 && element.Resource->GetDesc() == desc;
		if (bCanReuse)
		{
			element.LastUsedFrame = m_frame;
			return element.Resource;
		}
	}

	m_elements.push_back({.Resource = std::make_shared<PooledResource>(m_dynamicRhi, desc, name), .LastUsedFrame = m_frame});
	auto acquire = m_elements.back().Resource;
	return acquire;
}

void TransientResourcePool::ReleaseUnused() noexcept
{
	for (Element& element : m_elements)
	{
		const bool bUseCountAboveLimit = element.Resource.use_count() > 1;
		if (bUseCountAboveLimit)
		{
			element.LastUsedFrame = m_frame;
		}
	}

	std::erase_if(
		m_elements,
		[this](const Element& element)
		{
			const bool bMatches = m_frame - element.LastUsedFrame > UnusedFrameLimit;
			return bMatches;
		});
	++m_frame;
}
