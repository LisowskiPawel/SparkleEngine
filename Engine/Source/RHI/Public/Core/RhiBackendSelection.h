#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Core/RhiBackendApi.h"

#include <string_view>

SPARKLE_RHI_API const char* RhiBackendApiToString(RhiBackendApi api) noexcept;
SPARKLE_RHI_API bool TryParseRhiBackendApi(std::string_view value, RhiBackendApi& outApi) noexcept;
SPARKLE_RHI_API RhiBackendApi ResolveBuildDefaultRhiBackendApi() noexcept;
