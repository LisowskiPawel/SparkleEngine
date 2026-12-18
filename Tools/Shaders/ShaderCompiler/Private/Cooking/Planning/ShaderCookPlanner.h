#pragma once

#include "Cooking/ShaderCookSettings.h"
#include "Contracts/ShaderContractCatalog.h"

#include <cstddef>
#include <vector>

class ShaderDependencyManifest;

std::vector<std::size_t> SelectShadersForCook(const ShaderCookSettings& settings, const ShaderDependencyManifest& dependencyManifest, const ShaderContractCatalog& catalog);
