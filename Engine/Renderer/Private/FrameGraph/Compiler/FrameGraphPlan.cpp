#include "FrameGraph/Compiler/FrameGraphPlan.h"

void FrameGraphTransientLifetime::RequireViewsForState(ResourceState state) noexcept
{
	bRequiresShaderResourceView |= state == ResourceState::ShaderResource;
	bRequiresUnorderedAccessView |= state == ResourceState::UnorderedAccess;
}

void FrameGraphPlan::Clear() noexcept
{
	passes.clear();
	resourcePlanningStates.clear();
	exportedTextures.clear();
	transients.clear();
	executionOrder.clear();
	initialTransientAliasingBarriers.clear();
	initialBarriers.clear();
	finalBarriers.clear();
	submissionBatches.clear();
	recording.Clear();
}
