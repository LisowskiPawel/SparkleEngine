// Entry point of the editor product for a project executable.

#pragma once

#include "Application/Public/ApplicationAPI.h"
#include "Editor/Public/Console/ConsoleOutputRecord.h"

#include <functional>
#include <stop_token>

using EditorShaderCompileAction = std::function<ConsoleOutputRecord(bool bGenerateSymbols, std::stop_token cancellation)>;

SPARKLE_APPLICATION_EDITOR_API int RunEditorApplication(EditorShaderCompileAction compileShaders = {});
