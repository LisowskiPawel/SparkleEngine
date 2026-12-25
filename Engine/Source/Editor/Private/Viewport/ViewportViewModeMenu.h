// Lets the user choose what the viewport shows: the lit image or one of its diagnostic visualizations.

#pragma once

#include "Shaders/Resources/RenderViewModeConstants.hlsli"

RenderViewMode DrawViewportViewModeMenu(RenderViewMode viewMode, bool bDisableInteraction, bool bCompact);
