// Guards the C++/shader binding contract: a compiled shader must expose exactly what its C++ parameters declare.

#pragma once

struct ShaderCompileJob;
struct ShaderReflection;

void VerifyCookedShaderParameters(const ShaderCompileJob& job, const ShaderReflection& reflection);
