// Entry point of the Showcase Editor: resolves the workspace and runs the editor application.

#include "Application/Public/EditorApplicationLaunch.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "EditorShaderCompile.h"
#include "ToolSupport/Public/ToolOutputPaths.h"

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
		return RunEditorApplication(RecompileShowcaseShaders);
	}
	return RunEditorApplication();
}
