#pragma once

#include <string_view>

struct EngineRenderingSettingsState;

bool DrawRenderingSettings(EngineRenderingSettingsState& draft, std::string_view filter);
