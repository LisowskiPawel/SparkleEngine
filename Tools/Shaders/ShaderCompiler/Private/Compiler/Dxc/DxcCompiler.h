// Compiles one shader job with DXC and verifies its reflection against the registered parameters.

#pragma once

#include "Compiler/ShaderCompileJob.h"

// Independent jobs may run on separate threads.
ShaderCompileResult CompileShader(const ShaderCompileJob& job, ShaderSourceSnapshot& sources);
