#pragma once

#include "Core/RhiBackendApi.h"

#include <nlohmann/json_fwd.hpp>

nlohmann::json ResolveGpuCrashLaunchIdentity(ERhiBackendApi api, bool bCheckShaderSymbols);
