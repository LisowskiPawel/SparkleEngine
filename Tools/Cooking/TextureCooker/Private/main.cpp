#include "App/TextureCookerApplication.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "ToolMain.h"
#include "ToolOutputPaths.h"

int main(int argc, char** argv)
{
	SparkleTools::InitializeShowcasePaths(Filesystem::ResolveWorkspaceRootPath());
	return SparkleTools::RunToolMain(argc, argv, RunTextureCooker);
}
