// Declares the running executable's path and directory.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <filesystem>

namespace Filesystem
{
	SPARKLE_CORE_API std::filesystem::path GetExecutablePath();
	SPARKLE_CORE_API std::filesystem::path GetExecutableDirectory();
}
