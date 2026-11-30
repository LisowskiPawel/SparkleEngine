#pragma once

#include "Diagnostics/AssetCookerDiagnostics.h"
#include "Planning/ProjectCookPlan.h"

#include <filesystem>

bool BuildTextureCookRequests(const AssetCookerProjectCookPlan& plan, AssetCookerDiagnostics& diagnostics, const std::filesystem::path& outputPath);
