// Records the last submission of a retired frame graph and releases it once that submission completes.

#include "Frame/FrameExecutionRetirementQueue.h"

#include "Passes/RenderFrame.h"
#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Device/RhiDeviceResources.h"

#include <utility>

FrameExecutionRetirementQueue::FrameExecutionRetirementQueue() noexcept = default;

FrameExecutionRetirementQueue::~FrameExecutionRetirementQueue() noexcept = default;

void FrameExecutionRetirementQueue::Retire(const RhiDeviceResources& deviceResources, std::unique_ptr<FrameGraph> graph, std::vector<std::unique_ptr<RenderFrame>> renderFrames) noexcept
{
	if (graph == nullptr)
	{
		return;
	}

	m_retiredExecutions.push_back(RetiredFrameExecution{.LastUse = deviceResources.CaptureLastSubmittedState(), .Graph = std::move(graph), .RenderFrames = std::move(renderFrames)});
}

void FrameExecutionRetirementQueue::Poll(const RhiDeviceResources& deviceResources) noexcept
{
	std::erase_if(m_retiredExecutions, [&deviceResources](const RetiredFrameExecution& execution) { return deviceResources.IsSubmissionStateComplete(execution.LastUse); });
}
