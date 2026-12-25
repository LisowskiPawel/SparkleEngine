// Cooks the selected shaders: plans the jobs, compiles them in parallel and replaces the cooked artifacts.

#pragma once

struct ShaderCookSettings;

// Returns false when the selection has nothing to compile or remove.
bool CookShaders(const ShaderCookSettings& settings);
