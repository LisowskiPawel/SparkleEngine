// Turns the scene's lights into the rows the lighting shaders read.

#pragma once

#include "GameFramework/Public/Rendering/RenderSceneUpdate.h"

#include <span>

struct RenderSceneFrame;

// Leaves out a light that is hidden or whose kind is switched off.
void GatherLights(std::span<const RenderLightData> lights, RenderSceneFrame& frame);
