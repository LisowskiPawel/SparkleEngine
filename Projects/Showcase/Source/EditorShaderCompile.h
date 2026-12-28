// Lets a running Showcase Editor recompile the project's shaders.

#pragma once

#include "Editor/Public/Console/ConsoleOutputRecord.h"

#include <stop_token>

ConsoleOutputRecord RecompileShowcaseShaders(bool bGenerateSymbols, std::stop_token cancellation);
