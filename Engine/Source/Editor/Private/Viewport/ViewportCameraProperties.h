// Lets the user adjust how the editor viewport's camera projects, moves and exposes the scene.

#pragma once

class EditorViewportSettings;
struct RenderViewportExtent;

void DrawViewportCameraProperties(EditorViewportSettings& settings, RenderViewportExtent extent, bool bDisableInteraction);
