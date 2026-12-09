#include "PCH.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

RenderOutputFlags operator|(RenderOutputFlags lhs, RenderOutputFlags rhs) noexcept
{
	return static_cast<RenderOutputFlags>(static_cast<std::uint16_t>(lhs) | static_cast<std::uint16_t>(rhs));
}

RenderOutputFlags operator&(RenderOutputFlags lhs, RenderOutputFlags rhs) noexcept
{
	return static_cast<RenderOutputFlags>(static_cast<std::uint16_t>(lhs) & static_cast<std::uint16_t>(rhs));
}

RenderOutputFlags& operator|=(RenderOutputFlags& lhs, RenderOutputFlags rhs) noexcept
{
	lhs = lhs | rhs;
	return lhs;
}

bool HasAnyRenderOutputFlags(RenderOutputFlags flags, RenderOutputFlags test) noexcept
{
	return (flags & test) != RenderOutputFlags::None;
}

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

ViewportCaptureResult::operator bool() const noexcept
{
	return Status == ViewportCaptureStatus::Succeeded;
}

ViewportCaptureId::operator bool() const noexcept
{
	return Value != 0;
}
