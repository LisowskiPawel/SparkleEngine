// The controls each section of the rendering panel contributes.

#pragma once

struct ConsoleVariableControlRequest;

void DrawDisplaySettings(ConsoleVariableControlRequest& edits);
void DrawToneMappingSettings(ConsoleVariableControlRequest& edits);
void DrawGeometrySettings(ConsoleVariableControlRequest& edits);
void DrawLightingDenoisingSettings(ConsoleVariableControlRequest& edits);
void DrawRayTracingSceneSettings(ConsoleVariableControlRequest& edits);
void DrawUpscalingSettings(ConsoleVariableControlRequest& edits);
