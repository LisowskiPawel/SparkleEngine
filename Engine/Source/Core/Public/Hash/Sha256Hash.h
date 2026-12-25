// Content identity: the cryptographic digest that names the exact bytes of a file or payload.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstddef>
#include <filesystem>
#include <span>
#include <string>

namespace Hash
{
	// Content identity uses the same lowercase digest for files and in-memory payloads.
	SPARKLE_CORE_API std::string Sha256Hex(const std::filesystem::path& path);
	SPARKLE_CORE_API std::string Sha256Hex(std::span<const std::byte> bytes);
}
