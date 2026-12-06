#pragma once

#include "Backend/ShaderBackendCapabilities.h"

#include <cstdint>
#include <string>
#include <string_view>

struct ShaderBackendDescriptor final
{
	std::string_view Name;
	ShaderBackendCapabilities Capabilities;
	std::uint64_t Version = 0;
};

ShaderBackendDescriptor QueryShaderBackend(std::string_view name);
std::string ResolveShaderBackendName(std::string_view sourcePath, ShaderTarget target, std::string_view requestedName);
