#pragma once

#include <filesystem>
#include <string_view>

// Virtual shader paths name files below the /Engine and /Project shader roots.
namespace ShaderSourceMounts
{
	void ValidateVirtualPath(std::string_view path);
	std::filesystem::path ResolvePhysicalPath(std::string_view virtualPath);
}
