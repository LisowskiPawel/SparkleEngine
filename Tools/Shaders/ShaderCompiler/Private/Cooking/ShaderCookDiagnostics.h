#pragma once

#include <string>

struct ShaderCompileRequest;
struct ShaderCompileJob;

std::string FormatShaderCompileRequest(const ShaderCompileRequest& request);
std::string FormatShaderCompileJob(const ShaderCompileJob& job);
