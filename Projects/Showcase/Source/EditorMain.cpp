// The Showcase Editor product: the editor application bound to the Showcase project.

#include "Application/Public/EditorApplicationLaunch.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "EditorShaderCompile.h"
#include "Workspace/Public/ToolOutputPaths.h"

#include <filesystem>
#include <system_error>

int wmain()
{
	const auto workspaceRoot = Filesystem::ResolveWorkspaceRootPath();
	SparkleTools::InitializeShowcasePaths(workspaceRoot);

	// Shaders can be recompiled only from a source workspace; a packaged product runs without that action.
	std::error_code error;
	const bool bSourceWorkspace = std::filesystem::is_regular_file(Filesystem::GetWorkspaceRootPath() / "CMakeLists.txt", error);
	if (bSourceWorkspace)
	{
		const int resolvedWmain = RunEditorApplication(RecompileShowcaseShaders);
		return resolvedWmain;
	}

	const int resolvedWmain = RunEditorApplication();
	return resolvedWmain;
}
