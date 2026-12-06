#include "PCH.h"

#include "EditorApplicationLaunch.h"

#include "Editor/Host/EditorApplication.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <utility>

int RunEditorApplication(EditorShaderCompileAction compileShaders)
{
	Threading::SetCurrentThreadRole("Sparkle.EditorThread");
	EditorApplication app(std::move(compileShaders));
	return app.Launch("Sparkle Editor could not complete the operation");
}
