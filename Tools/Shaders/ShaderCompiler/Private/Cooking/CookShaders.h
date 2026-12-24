#pragma once

struct ShaderCookSettings;

// Returns false when the selection has nothing to publish.
bool CookShaders(const ShaderCookSettings& settings);
