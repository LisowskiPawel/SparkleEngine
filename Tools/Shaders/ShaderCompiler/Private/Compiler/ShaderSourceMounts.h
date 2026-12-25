// The virtual shader path space: which authored files a shader may name and where they live on disk.

#pragma once

#include <filesystem>
#include <string_view>

namespace ShaderSourceMounts
{
	void ValidateVirtualPath(std::string_view path);
	std::filesystem::path ResolvePhysicalPath(std::string_view virtualPath);
}
