#pragma once

#include "Editor/Public/Console/ConsoleOutput.h"

#include <functional>
#include <stop_token>

// Tooling supplies this blocking operation. Application runs it off the Editor
// thread; Engine does not resolve tools or build cook arguments.
using EditorShaderCompileAction = std::function<ConsoleCommandResult(bool bGenerateSymbols, std::stop_token cancellation)>;
