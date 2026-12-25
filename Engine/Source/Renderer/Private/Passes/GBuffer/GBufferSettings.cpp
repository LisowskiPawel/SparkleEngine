// Console variables that select how the GBuffer is produced.

#include "Passes/GBuffer/GBufferSettings.h"

ConsoleVariable<GBufferAlgorithm> CVarGBufferAlgorithm("r.GBuffer.Algorithm", GBufferAlgorithm::Rasterized, "GBuffer algorithm: 0=rasterized, 1=ray tracing.", ConsoleVariableScope::UserSetting);
