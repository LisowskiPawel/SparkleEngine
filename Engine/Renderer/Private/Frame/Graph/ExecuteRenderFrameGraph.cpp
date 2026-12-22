#include "Frame/FramePipeline.h"

#include "FrameGraph/FrameGraph.h"
#include "RHI/Public/Device/RenderDeviceServices.h"

void FramePipeline::ExecuteFrame()
{
	const FrameGraphPlan& plan = m_frameGraph->Compile();
	m_frameGraph->PreparePasses();
	m_frameGraph->Execute(plan, m_deviceServices, m_frameScheduler);
}
