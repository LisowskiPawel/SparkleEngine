// The compiler backend: turns one compile job into verified code and reflection, plus debug evidence when asked.

#pragma once

#include "Compiler/ShaderCompileJob.h"

// Independent jobs may run on separate threads.
ShaderCompileResult CompileShader(const ShaderCompileJob& job, ShaderSourceSnapshot& sources);
