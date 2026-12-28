// Records which build and which cooked shaders a GPU crash belongs to.

#pragma once

#include "Core/Public/Files/DirectoryReadLock.h"
#include "RHI/Public/Diagnostics/RhiGpuCrash.h"

#include <memory>
#include <nlohmann/json_fwd.hpp>

// The lock keeps the matching shader files in place for as long as the session may report on them; it stays empty without a match.
nlohmann::json ResolveGpuCrashLaunchIdentity(RhiBackendApi api, const RhiGpuCrashPaths& paths, std::unique_ptr<Files::DirectoryReadLock>& shaderFilesLock);
