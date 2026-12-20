#include "FrameGraph/FrameGraphResourceResolver.h"

#include <cassert>

void FrameGraphResourceResolver::RegisterResource(FrameGraphResourceHandle handle) noexcept
{
	assert(handle.IsValid() && handle.index == m_resolvedAccessEntries.size() && "Register frame graph resource access in handle order.");
	m_resolvedAccessEntries.emplace_back();
}

void FrameGraphResourceResolver::SetResolvedAccess(FrameGraphResourceHandle handle, const FrameGraphResourceAccess& access) noexcept
{
	GetResolvedAccess(handle) = access;
}

FrameGraphResourceAccess& FrameGraphResourceResolver::GetResolvedAccess(FrameGraphResourceHandle handle) noexcept
{
	assert(handle.index < m_resolvedAccessEntries.size() && "FrameGraph resource access is not resolved.");
	return m_resolvedAccessEntries[handle.index];
}

const FrameGraphResourceAccess& FrameGraphResourceResolver::GetResolvedAccess(FrameGraphResourceHandle handle) const noexcept
{
	assert(handle.index < m_resolvedAccessEntries.size() && "FrameGraph resource access is not resolved.");
	return m_resolvedAccessEntries[handle.index];
}
