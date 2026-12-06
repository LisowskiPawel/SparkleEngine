#include "Core/Public/Paths/FileSystemPaths.h"
#include "EditorApplicationLaunch.h"
#include "SparkleLauncher/EditorShaderCompilation.h"

int wmain()
{
	const auto workspaceRoot = Filesystem::ResolveWorkspaceRootPath();
	Filesystem::InitializeContentPaths(workspaceRoot);
	return RunEditorApplication(SparkleLauncher::BindEditorShaderCompilation(workspaceRoot));
}
