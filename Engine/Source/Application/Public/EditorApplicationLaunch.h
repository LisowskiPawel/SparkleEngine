// Entry point of the editor product, with the project's shader compile action.

#pragma once

#include "Application/Public/ApplicationAPI.h"
#include "Editor/Public/Console/ConsoleOutput.h"

#include <functional>
#include <stop_token>

using EditorShaderCompileAction = std::function<ConsoleOutputRecord(bool bGenerateSymbols, std::stop_token cancellation)>;

SPARKLE_APPLICATION_EDITOR_API int RunEditorApplication(EditorShaderCompileAction compileShaders = {});
