// One shader cook from selection to accepted output: decides what runs and in which order.

#pragma once

struct ShaderCookSettings;

// Returns false when the selection has nothing to compile or remove.
bool CookShaders(const ShaderCookSettings& settings);
