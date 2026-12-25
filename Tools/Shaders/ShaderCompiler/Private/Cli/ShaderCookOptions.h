// The cook tool's external inputs: turns what the user and the environment ask for into cook settings and output locations.

#pragma once

#include <optional>

struct ShaderCookSettings;

// Returns the process exit code when the command line ends the run: help was shown or the arguments were rejected.
std::optional<int> ParseShaderCookOptions(int argc, char** argv, ShaderCookSettings& settings);

// SPARKLE_SHADER_COOKED_ROOT redirects the cooked output, which the command-line validation uses.
void InitializeShaderCookPaths();
