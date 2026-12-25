// The compiler invocation policy: how a job's stage, target and cook options translate into compiler flags.

#pragma once

#include <string>
#include <vector>

struct ShaderCompileJob;

// Everything the compiler receives besides the source. The compile identity hashes these arguments.
std::vector<std::string> BuildDxcArguments(const ShaderCompileJob& job);
