#include "App/TextureCookerApplication.h"

#include "Core/Public/Paths/FileSystemPaths.h"
#include "ToolMain.h"
#include "ToolOutputPaths.h"

int main(int argc, char** argv)
{
	SparkleTools::InitializeShowcasePaths(Filesystem::ResolveWorkspaceRootPath());
	return SparkleTools::RunToolMain(argc, argv, RunTextureCooker);
}
