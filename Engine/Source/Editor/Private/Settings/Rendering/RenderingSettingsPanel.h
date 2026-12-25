// The rendering part of the settings window: which rendering settings the user can change and how they are grouped.

#pragma once

#include <string_view>

struct CVarControlRequest;

// Draws the sections matching filter and appends the user's edits.
void DrawRenderingSettings(std::string_view filter, CVarControlRequest& edits);
