// Keeps replaced frame resources alive until the GPU no longer uses them.

#pragma once

#include "RHI/Public/Commands/RhiQueue.h"

#include <memory>
#include <vector>

struct RenderFrame;
class FrameGraph;
class RhiDeviceResources;

class FrameExecutionRetirementQueue final
{
public:
	FrameExecutionRetirementQueue() noexcept;
	~FrameExecutionRetirementQueue() noexcept;

	FrameExecutionRetirementQueue(const FrameExecutionRetirementQueue&) = delete;
	FrameExecutionRetirementQueue& operator=(const FrameExecutionRetirementQueue&) = delete;
	FrameExecutionRetirementQueue(FrameExecutionRetirementQueue&&) = delete;
	FrameExecutionRetirementQueue& operator=(FrameExecutionRetirementQueue&&) = delete;

	void Retire(const RhiDeviceResources& deviceResources, std::unique_ptr<FrameGraph> graph, std::vector<std::unique_ptr<RenderFrame>> renderFrames) noexcept;
	void Poll(const RhiDeviceResources& deviceResources) noexcept;

private:
	struct RetiredFrameExecution final
	{
		RhiSubmissionState LastUse;
		std::unique_ptr<FrameGraph> Graph;
		std::vector<std::unique_ptr<RenderFrame>> RenderFrames;
	};

	std::vector<RetiredFrameExecution> m_retiredExecutions;
};
