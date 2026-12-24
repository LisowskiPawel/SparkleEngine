#pragma once

#include <map>
#include <optional>
#include <string>
#include <string_view>

// Diagnostic builds prove that the captured shader sources belong to this compiler's source candidate.
// Returns the product identity to export, or nothing for a build without GPU crash debugging.
std::optional<std::string> ReadShaderSourceReceipt(std::string_view executableHash, const std::map<std::string, std::string, std::less<>>& capturedSources);
