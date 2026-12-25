// The contract between a frontend and the renderer for one viewport: what to render into it and how its requests are told apart.

#include "Renderer/Public/Viewport/ViewportContracts.h"

bool RenderViewportExtent::IsValid() const noexcept
{
	return Width > 0 && Height > 0;
}

bool RenderViewportExtent::operator==(const RenderViewportExtent& other) const noexcept
{
	return Width == other.Width && Height == other.Height;
}

RenderViewSelectionToken::operator bool() const noexcept
{
	return Value != 0;
}
