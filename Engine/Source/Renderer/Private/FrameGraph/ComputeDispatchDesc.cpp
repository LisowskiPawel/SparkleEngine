// Sizes a compute dispatch in thread groups.

#include "FrameGraph/ComputeDispatchDesc.h"

#include "Core/Public/Math/MathUtils.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

ComputeDispatchDesc ComputeDispatchDesc::Cover2D(RenderViewportExtent extent, std::uint32_t threadsX, std::uint32_t threadsY) noexcept
{
	const std::uint32_t groupsX = MathUtils::DivideRoundUp(extent.Width, threadsX);
	const std::uint32_t groupsY = MathUtils::DivideRoundUp(extent.Height, threadsY);
	ComputeDispatchDesc cover2D = {groupsX, groupsY, 1u};
	return cover2D;
}
