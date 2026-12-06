#pragma once

#include "Planning/CookDependencies.h"
#include "TextureCookRequestList.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <vector>

struct ShowcaseCookPlan;

struct AcceptedTextureRequests final
{
	CookDependencies dependencies;
	std::vector<TextureCookRequest> requests;
};

std::optional<AcceptedTextureRequests> ReadAcceptedTextureRequests(const std::filesystem::path& cache);
bool CanReuseTextureRequests(const ShowcaseCookPlan& plan, const CookDependencies& dependencies);

std::vector<TextureCookRequest> FindStaleTextures(std::span<const TextureCookRequest> requests, const AcceptedTextureRequests* accepted, std::uint64_t observedBefore, CookDependencies& dependencies);
