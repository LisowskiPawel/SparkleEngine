#include "Core/Public/Paths/FileSystemPaths.h"
#include "EditorApplicationLaunch.h"
#include "SparkleLauncher/EditorShaderCompilation.h"

int wmain()
{
	Filesystem::InitializeContentPaths();
	return RunEditorApplication(SparkleLauncher::BindEditorShaderCompilation(Filesystem::GetWorkspaceRootPath()));
}
