// Encodes the runtime shader map and code library, merging new compiles with entries kept from the accepted set.

#pragma once

#include "Core/Public/Files/StagedFileSet.h"

#include <span>

struct ShaderCompileResult;
struct ShaderCookPlan;

void WriteShaderArtifacts(const ShaderCookPlan& plan, std::span<const ShaderCompileResult> results, bool bRetainAcceptedEntries, const Files::StagedFile& map, const Files::StagedFile& library);
