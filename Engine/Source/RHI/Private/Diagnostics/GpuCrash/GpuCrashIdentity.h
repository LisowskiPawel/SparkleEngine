#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"

#include <memory>
#include <nlohmann/json_fwd.hpp>

namespace Files
{
	class DirectoryReadLock;
}

nlohmann::json ResolveGpuCrashLaunchIdentity(RhiBackendApi api, std::unique_ptr<Files::DirectoryReadLock>& shaderPublication);
