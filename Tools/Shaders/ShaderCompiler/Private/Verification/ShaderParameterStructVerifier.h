#pragma once

struct ShaderCompileJob;
struct ShaderReflection;

void VerifyCookedShaderParameters(const ShaderCompileJob& job, const ShaderReflection& reflection);
