#pragma once

#include "TextureCookRequestList.h"

#include <filesystem>
#include <span>

struct CookDependencies;
struct ShowcaseCookPlan;

inline constexpr char kTextureCookRequestsFile[] = "Requests.txt";
inline constexpr char kTextureCookDependenciesFile[] = "Dependencies.json";

bool PrepareAndPublishTextures(
    const ShowcaseCookPlan& plan,
    const std::filesystem::path& cache,
    const std::filesystem::path& executable,
    const CookDependencies* previousDependencies,
    std::span<const TextureCookRequest> requests,
    std::span<const TextureCookRequest> stale,
    CookDependencies& dependencies);
