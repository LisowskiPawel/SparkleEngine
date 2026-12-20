#include "FrameGraph/FrameGraphResourceStateTracker.h"

#include <cassert>

void FrameGraphResourceStateTracker::RegisterResource(FrameGraphResourceHandle handle, ResourceState initialState) noexcept
{
	assert(handle.IsValid() && handle.index == m_runtimeStates.size() && "Register frame graph resource states in handle order.");
	m_runtimeStates.push_back(initialState);
}

void FrameGraphResourceStateTracker::UpdateCurrentState(FrameGraphResourceHandle handle, ResourceState currentState) noexcept
{
	assert(handle.index < m_runtimeStates.size() && "FrameGraph resource state is not tracked.");
	m_runtimeStates[handle.index] = currentState;
}

ResourceState FrameGraphResourceStateTracker::GetRuntimeState(FrameGraphResourceHandle handle) const noexcept
{
	assert(handle.index < m_runtimeStates.size() && "FrameGraph resource state is not tracked.");
	return m_runtimeStates[handle.index];
}
