#include "Cli/ShaderCompilerCli.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolMain.h"
#include "ToolOutputPaths.h"

static int RunShaderCompilerWithContentRoots(int argc, char** argv)
{
	std::string cookedRoot;
	Environment::TryGetVariable("SPARKLE_SHADER_COOKED_ROOT", cookedRoot);
	SparkleTools::InitializeShowcasePaths(Filesystem::ResolveWorkspaceRootPath(), Strings::ToWide(cookedRoot));
	return RunShaderCompiler(argc, argv);
}

int main(int argc, char** argv)
{
	return SparkleTools::RunToolMain(argc, argv, RunShaderCompilerWithContentRoots);
}
