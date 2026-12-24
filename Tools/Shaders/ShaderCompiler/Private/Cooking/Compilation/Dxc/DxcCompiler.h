#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"

// Compiles and verifies one shader. Independent jobs may run on separate threads.
ShaderCompileResult CompileShader(const ShaderCompileJob& job);
