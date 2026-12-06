#pragma once

#include "Planning/ShowcaseCookPlan.h"

// A false result means TextureCooker already reported the failure.
bool CookTextures(const ShowcaseCookPlan& plan, const std::filesystem::path& scratch, const std::filesystem::path& worker);
void CookSceneAssets(const ShowcaseCookPlan& plan, const std::filesystem::path& scratch);
