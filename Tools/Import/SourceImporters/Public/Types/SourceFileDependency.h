#pragma once

#include <filesystem>

struct SourceFileDependency final
{
	std::filesystem::path path;
	bool bAvailable;
};
