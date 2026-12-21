#pragma once

#include "Assets/Shaders/Resources/RenderViewModeConstants.hlsli"

#include <optional>

std::optional<RenderViewMode> DrawViewportViewModeMenu(RenderViewMode currentViewMode, bool bDisableInteraction, bool bCompact);
