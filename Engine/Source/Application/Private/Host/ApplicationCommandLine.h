// Reads the product command line: startup console variable overrides and the graphics selection.

#pragma once

#include "Renderer/Public/RendererGraphicsLaunch.h"

// Applies each --cvar override as it is parsed and returns the graphics selection.
RendererGraphicsLaunch ApplyApplicationCommandLine();
