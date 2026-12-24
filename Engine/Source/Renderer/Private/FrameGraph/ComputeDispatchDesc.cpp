#include "FrameGraph/ComputeDispatchDesc.h"

#include "Core/Public/Math/MathUtils.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

ComputeDispatchDesc ComputeDispatchDesc::Cover2D(RenderViewportExtent extent, std::uint32_t threadsX, std::uint32_t threadsY) noexcept
{
	return {MathUtils::DivideRoundUp(extent.Width, threadsX), MathUtils::DivideRoundUp(extent.Height, threadsY), 1u};
}
