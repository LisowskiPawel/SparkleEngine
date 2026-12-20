#include "FrameGraph/Compiler/FrameGraphPlan.h"

void FrameGraphTransientLifetime::RequireViewsForState(ResourceState state) noexcept
{
	bRequiresShaderResourceView |= state == ResourceState::ShaderResource;
	bRequiresUnorderedAccessView |= state == ResourceState::UnorderedAccess;
}

void FrameGraphTransientPlan::Clear() noexcept
{
	resources.clear();
	physicalBlocks.clear();
}

void FrameGraphPlan::Clear() noexcept
{
	passes.clear();
	resourcePlanningStates.clear();
	productRoots.clear();
	transients.Clear();
	executionOrder.clear();
	initialTransientAliasingBarriers.clear();
	initialBarriers.clear();
	finalBarriers.clear();
	submissionBatches.clear();
	recording.Clear();
}
