#include "Memory/RhiRecordingResourceSnapshot.h"
#include "Memory/RhiRecordingResourceLifetime.h"

#include <algorithm>
#include <cstdint>

RhiRecordingResourceSnapshot::RhiRecordingResourceSnapshot(std::size_t capacity)
{
	m_resources.reserve(capacity);
}

RhiRecordingResourceSnapshot::~RhiRecordingResourceSnapshot() noexcept
{
	for (const Entry& entry : m_resources)
	{
		entry.Lifetime->Release();
	}
}

void RhiRecordingResourceSnapshot::Add(RhiResourceHandle handle, RhiRecordingResourceLifetime& lifetime, std::size_t resourceIndex)
{
	m_resources.push_back({handle, &lifetime, resourceIndex});
	lifetime.Retain();
}

static std::uintptr_t ResourceHandleValue(const RhiRecordingResourceSnapshot::Entry& entry) noexcept
{
	return reinterpret_cast<std::uintptr_t>(entry.Handle.Value);
}

void RhiRecordingResourceSnapshot::SortByHandle() noexcept
{
	std::ranges::sort(m_resources, {}, ResourceHandleValue);
}

const RhiRecordingResourceSnapshot::Entry* RhiRecordingResourceSnapshot::Find(RhiResourceHandle handle) const noexcept
{
	if (!handle)
	{
		return nullptr;
	}
	const auto found = std::ranges::lower_bound(m_resources, reinterpret_cast<std::uintptr_t>(handle.Value), {}, ResourceHandleValue);
	return found != m_resources.end() && found->Handle.Value == handle.Value ? &*found : nullptr;
}
