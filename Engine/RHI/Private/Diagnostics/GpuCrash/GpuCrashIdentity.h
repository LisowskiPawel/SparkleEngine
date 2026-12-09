#pragma once

#include "Core/RhiBackendApi.h"

#include <filesystem>
#include <nlohmann/json_fwd.hpp>

nlohmann::json ResolveGpuCrashLaunchIdentity(ERhiBackendApi api, const std::filesystem::path& shaderExport);
