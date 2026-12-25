// Builds the DXC arguments of one compile job: everything the compiler receives besides the source.

#pragma once

#include <string>
#include <vector>

struct ShaderCompileJob;

// The compile identity hashes these arguments.
std::vector<std::string> BuildDxcArguments(const ShaderCompileJob& job);
