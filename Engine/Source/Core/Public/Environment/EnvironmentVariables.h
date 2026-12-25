// Declares the reads of process environment variables as text and as on/off flags.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <string>

namespace Environment
{
	SPARKLE_CORE_API bool TryGetVariable(const char* name, std::string& outValue) noexcept;
	SPARKLE_CORE_API bool GetFlag(const char* name) noexcept;
}
