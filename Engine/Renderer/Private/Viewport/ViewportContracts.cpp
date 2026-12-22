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

ViewportCaptureId::operator bool() const noexcept
{
	return Value != 0;
}
