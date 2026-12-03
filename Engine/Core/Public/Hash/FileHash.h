#pragma once

#include "HashUtils.h"

#include <filesystem>
#include <string>

namespace Hash
{
	SPARKLE_CORE_API bool TrySha256File(const std::filesystem::path& path, Sha256Digest& outHash, std::string& outErrorMessage);
}
