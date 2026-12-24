#pragma once

#include <filesystem>
#include <string>
#include <string_view>

// Virtual shader paths name files below the /Engine and /Project shader roots.
namespace ShaderSourceMounts
{
	void ValidateVirtualPath(std::string_view path);
	std::string ResolveInclude(std::string_view includerPath, std::string_view includePath);
	std::filesystem::path ResolvePhysicalPath(std::string_view virtualPath);
}
