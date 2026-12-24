#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"

#include <memory>
#include <nlohmann/json_fwd.hpp>

namespace Files
{
	class FileSetReadScope;
}

nlohmann::json ResolveGpuCrashLaunchIdentity(ERhiBackendApi api, std::unique_ptr<Files::FileSetReadScope>& shaderPublication);
