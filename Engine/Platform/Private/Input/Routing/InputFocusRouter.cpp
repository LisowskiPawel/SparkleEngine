#include "PCH.h"
#include "Input/Routing/InputFocusRouter.h"

InputLayer InputFocusRouter::BeginFrame(bool bInteractionDisabled, bool bTextInputActive)
{
	m_targetRegions.clear();
	m_bInteractionDisabled = bInteractionDisabled;
	const bool bFirstFrame = !m_bHasRoutingFrame;
	const bool bUiOwnsInteraction = bInteractionDisabled || bTextInputActive;
	m_bHasRoutingFrame = true;
	return bFirstFrame || bUiOwnsInteraction ? InputLayer::UI : m_activeTargetLayer;
}

void InputFocusRouter::RegisterTargetRegion(float left, float top, float right, float bottom, InputLayer targetLayer)
{
	const TargetRegion region{left, top, right, bottom, targetLayer};
	if (region.IsValid())
	{
		m_targetRegions.push_back(region);
	}
}

InputLayer InputFocusRouter::ResolveTargetLayer(const KeyboardEvent&) const noexcept
{
	return m_bInteractionDisabled ? InputLayer::UI : m_activeTargetLayer;
}

InputLayer InputFocusRouter::ResolveTargetLayer(const MouseButtonEvent& event) const noexcept
{
	const InputLayer focusedLayer = m_bInteractionDisabled ? InputLayer::UI : m_activeTargetLayer;
	return event.bPressed ? ResolvePointTarget(event.Position) : focusedLayer;
}

InputLayer InputFocusRouter::ResolveTargetLayer(const MouseMoveEvent& event) const noexcept
{
	const bool bUiHasFocus = m_bHasRoutingFrame && m_activeTargetLayer != InputLayer::Gameplay;
	return bUiHasFocus ? InputLayer::UI : ResolvePointTarget(event.Position);
}

InputLayer InputFocusRouter::ResolveTargetLayer(const MouseWheelEvent& event) const noexcept
{
	return ResolvePointTarget(event.Position);
}

InputLayer InputFocusRouter::GetActiveTargetLayer() const noexcept
{
	return m_activeTargetLayer;
}

void InputFocusRouter::SetActiveTargetLayer(InputLayer layer) noexcept
{
	m_activeTargetLayer = layer;
}

void InputFocusRouter::ResetFocus() noexcept
{
	m_activeTargetLayer = m_bHasRoutingFrame ? InputLayer::UI : InputLayer::Gameplay;
}

bool InputFocusRouter::TargetRegion::IsValid() const noexcept
{
	const bool bRoutedLayer = TargetLayer == InputLayer::Gameplay || TargetLayer == InputLayer::UI;
	const bool bNonEmptyBounds = Right > Left && Bottom > Top;
	return bRoutedLayer && bNonEmptyBounds;
}

bool InputFocusRouter::TargetRegion::Contains(MousePosition position) const noexcept
{
	const float x = static_cast<float>(position.X);
	const float y = static_cast<float>(position.Y);
	const bool bWithinX = x >= Left && x < Right;
	const bool bWithinY = y >= Top && y < Bottom;
	return bWithinX && bWithinY;
}

InputLayer InputFocusRouter::ResolvePointTarget(MousePosition position) const noexcept
{
	if (!m_bHasRoutingFrame)
	{
		return m_activeTargetLayer;
	}
	if (m_bInteractionDisabled)
	{
		return InputLayer::UI;
	}

	for (auto region = m_targetRegions.rbegin(); region != m_targetRegions.rend(); ++region)
	{
		if (region->Contains(position))
		{
			return region->TargetLayer;
		}
	}

	return InputLayer::UI;
}
