#pragma once

#include <span>
#include <string_view>

std::string_view ResolveImportedSceneName(const char* preferred, const char* fallback);
void WriteImportedSceneName(std::span<char> destination, std::string_view name, std::string_view kind, std::size_t index);
