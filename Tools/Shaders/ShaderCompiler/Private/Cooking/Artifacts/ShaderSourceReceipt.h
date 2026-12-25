// Ties exported shader sources to the source revision the diagnostic compiler was built from.

#pragma once

#include <map>
#include <optional>
#include <string>
#include <string_view>

// Returns the product identity to export, or nothing for a build without GPU crash debugging.
std::optional<std::string> ReadShaderSourceReceipt(std::string_view executableHash, const std::map<std::string, std::string, std::less<>>& capturedSources);
