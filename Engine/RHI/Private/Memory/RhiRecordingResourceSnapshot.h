#pragma once

#include "Resources/RhiResourceHandles.h"

#include <cstddef>
#include <vector>

class RhiRecordingResourceLifetime;

// A published view retains the native records until every reader releases its reference.
class RhiRecordingResourceSnapshot final
{
public:
	explicit RhiRecordingResourceSnapshot(std::size_t capacity);
	~RhiRecordingResourceSnapshot() noexcept;
	RhiRecordingResourceSnapshot(const RhiRecordingResourceSnapshot&) = delete;
	RhiRecordingResourceSnapshot& operator=(const RhiRecordingResourceSnapshot&) = delete;

	struct Entry final
	{
		RhiResourceHandle Handle;
		RhiRecordingResourceLifetime* Lifetime;
		std::size_t ResourceIndex;
	};

	void Add(RhiResourceHandle handle, RhiRecordingResourceLifetime& lifetime, std::size_t resourceIndex = 0);
	void SortByHandle() noexcept;
	const Entry* Find(RhiResourceHandle handle) const noexcept;

private:
	std::vector<Entry> m_resources;
};
