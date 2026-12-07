#pragma once

#include <filesystem>
#include <string>

namespace SparkleLauncher
{
	struct WindowsToolchain
	{
		std::filesystem::path ClangCl;
		std::filesystem::path LldLink;
		std::filesystem::path ResourceCompiler;
		std::filesystem::path Assembler;
		std::string EnvironmentProblem;
	};

	WindowsToolchain DiscoverWindowsToolchain();
}
