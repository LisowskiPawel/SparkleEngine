#pragma once

#include <string_view>

class EngineRenderingSettingsController;

void DrawRenderingSettings(EngineRenderingSettingsController& settings, bool bDisableInteraction, std::string_view filter);
