#pragma once

#include "FrameGraph/FrameGraphResourceTypes.h"

#include <vector>

class FrameGraphResourceStateTracker final
{
public:
	FrameGraphResourceStateTracker() = default;

	~FrameGraphResourceStateTracker() = default;

	FrameGraphResourceStateTracker(const FrameGraphResourceStateTracker&) = delete;
	FrameGraphResourceStateTracker& operator=(const FrameGraphResourceStateTracker&) = delete;
	FrameGraphResourceStateTracker(FrameGraphResourceStateTracker&&) = delete;
	FrameGraphResourceStateTracker& operator=(FrameGraphResourceStateTracker&&) = delete;

	void RegisterResource(FrameGraphResourceHandle handle, ResourceState initialState) noexcept;
	void UpdateCurrentState(FrameGraphResourceHandle handle, ResourceState currentState) noexcept;

	ResourceState GetRuntimeState(FrameGraphResourceHandle handle) const noexcept;

private:
	std::vector<ResourceState> m_runtimeStates;
};
