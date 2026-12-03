#include "Core/Public/Paths/FileSystemPaths.h"
#include "EditorApplicationLaunch.h"
#if SPARKLE_EDITOR_WITH_SHADER_COMPILATION
  #include "SparkleLauncher/EditorShaderCompilation.h"
#endif

int wmain()
{
	Filesystem::InitializeContentPaths(Filesystem::ResolveWorkspaceRootPath());
#if SPARKLE_EDITOR_WITH_SHADER_COMPILATION
	return RunEditorApplication(SparkleLauncher::RecompileEditorShaders);
#else
	return RunEditorApplication();
#endif
}
