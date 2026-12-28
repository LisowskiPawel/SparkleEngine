// The two stages of a cook run: textures first, then the scenes that reference them.

#pragma once

#include "ShowcaseCookPlan.h"
#include "TextureCooker/Public/TextureCooker.h"

// Both stages keep their cook records in the cache directory.
void CookTextures(const ShowcaseCookPlan& plan, const std::filesystem::path& cache);
void CookSceneAssets(const ShowcaseCookPlan& plan, const std::filesystem::path& cache);

// Every texture the planned scenes and the engine defaults need cooked.
std::vector<TextureCookRequest> CollectTextureCookRequests(const ShowcaseCookPlan& plan, const std::filesystem::path& cache);
