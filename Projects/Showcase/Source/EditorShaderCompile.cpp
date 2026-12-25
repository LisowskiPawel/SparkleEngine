// Lets a running Showcase Editor recompile the project's shaders.

#include "EditorShaderCompile.h"

#include "Assets/Public/Workspace/UserStatePaths.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Process/ChildProcess.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolSupport/Public/ToolOutputPaths.h"

#include <string>

static Process::ChildProcessRequest MakeCompileRequest(bool bGenerateSymbols, std::stop_token cancellation)
{
	const std::filesystem::path& workspace = Filesystem::GetWorkspaceRootPath();
	const auto outputs = SparkleTools::ResolveToolOutputPaths(workspace);

	Process::ChildProcessRequest request;
	request.ExecutablePath = outputs.ToolBinaryDirectory("ShaderCompiler", SPARKLE_EDITOR_TOOL_PROFILE) / "ShaderCompiler.exe";
	request.WorkingDirectory = SparkleTools::ShowcaseDirectory(workspace);
	request.LogPath = Filesystem::GetUserStateRootPath() / "Logs" / "ShaderCompile.txt";
	request.Cancellation = cancellation;
	request.Arguments = {"cook"};
	if (bGenerateSymbols)
	{
		request.Arguments.push_back("--debug-info");
	}
	return request;
}

static ConsoleOutputRecord DescribeCompileFailure(const Process::ChildProcessRequest& request, const Process::ChildProcessResult& result)
{
	if (result.bExecutableNotFound)
	{
		return ConsoleOutputRecord::Error("Build ShaderCompiler for " SPARKLE_EDITOR_TOOL_PROFILE " before recompiling from Editor. " + result.FailureReason);
	}

	constexpr std::size_t maximumOutputBytes = 2048;
	const std::string& output = result.CapturedOutput;
	const std::size_t tailStart = output.size() > maximumOutputBytes ? output.size() - maximumOutputBytes : 0;
	const std::string logPath = Strings::ToNarrow(request.LogPath.wstring());
	return ConsoleOutputRecord::Error("Shader compilation failed; see " + logPath + ".\n" + result.FailureReason + "\n" + output.substr(tailStart));
}

ConsoleOutputRecord RecompileShowcaseShaders(bool bGenerateSymbols, std::stop_token cancellation)
{
	const Process::ChildProcessRequest request = MakeCompileRequest(bGenerateSymbols, cancellation);
	const Process::ChildProcessResult result = Process::RunChildProcess(request);
	if (!result.Succeeded())
	{
		return DescribeCompileFailure(request, result);
	}

	return ConsoleOutputRecord::Success(bGenerateSymbols ? "Shaders recompiled with private symbols. See ShaderCompile.txt for the export path." : "Shaders recompiled.");
}
