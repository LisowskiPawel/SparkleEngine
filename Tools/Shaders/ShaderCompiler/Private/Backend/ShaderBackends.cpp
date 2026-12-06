#include "PCH.h"

#include "Backend/ShaderBackends.h"
#include "Compiler/ShaderCompilerToolchain.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <array>
#include <cctype>

struct ShaderBackendEntry final
{
	std::string_view Name;
	std::string_view SourceExtension;
	ShaderBackendCapabilities Capabilities;
};

static const std::array<ShaderBackendEntry, 2> kShaderBackends = {{
    {"dxc",
        ".hlsl",
        {.bSupportsDxil = true,
            .bSupportsSpirV = true,
            .bSupportsDxilRayTracingLibrary = true,
            .bSupportsSpirVRayTracingLibrary = true,
            .bSupportsDxilInlineRayQuery = true,
            .bSupportsSpirVInlineRayQuery = true}},
    {"slang", ".slang", {.bSupportsDxil = true, .bSupportsSpirV = true, .bSupportsSpirVRayTracingLibrary = true, .bSupportsSpirVInlineRayQuery = true}},
}};

static std::string NormalizeShaderBackendName(std::string_view name)
{
	std::string normalized(name);
	std::ranges::transform(normalized, normalized.begin(), [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
	return normalized;
}

static std::string GetVirtualSourceExtension(std::string_view sourcePath)
{
	const std::size_t separator = sourcePath.find_last_of('/');
	const std::size_t period = sourcePath.find_last_of('.');
	if (period == std::string_view::npos || (separator != std::string_view::npos && period < separator))
	{
		return {};
	}

	return NormalizeShaderBackendName(sourcePath.substr(period));
}

static const ShaderBackendEntry& GetShaderBackend(std::string_view name)
{
	const std::string normalized = NormalizeShaderBackendName(name);
	const auto backend = std::ranges::find(kShaderBackends, normalized, &ShaderBackendEntry::Name);
	if (backend == kShaderBackends.end())
	{
		throw Diagnostics::Error("Unknown shader backend '" + std::string(name) + "'.");
	}
	return *backend;
}

static std::string SelectAutomaticShaderBackendName(std::string_view sourcePath, ShaderTarget target)
{
	const std::string extension = GetVirtualSourceExtension(sourcePath);
	for (const ShaderBackendEntry& backend : kShaderBackends)
	{
		if (backend.SourceExtension == extension && backend.Capabilities.SupportsTarget(target))
		{
			return std::string(backend.Name);
		}
	}
	return {};
}

ShaderBackendDescriptor QueryShaderBackend(std::string_view name)
{
	const ShaderBackendEntry& backend = GetShaderBackend(name);
	return {.Name = backend.Name, .Capabilities = backend.Capabilities, .Version = ReadShaderCompilerToolchain().Version};
}

std::string ResolveShaderBackendName(std::string_view sourcePath, ShaderTarget target, std::string_view requestedName)
{
	std::string selectedName = NormalizeShaderBackendName(requestedName);
	if (selectedName.empty() || selectedName == "auto")
	{
		selectedName = SelectAutomaticShaderBackendName(sourcePath, target);
		if (selectedName.empty())
		{
			throw Diagnostics::Error("Unable to auto-select a shader backend for source '" + std::string(sourcePath) + "' and target '" + GetShaderTargetName(target) + "'.");
		}
	}

	const ShaderBackendEntry& backend = GetShaderBackend(selectedName);
	if (!backend.Capabilities.SupportsTarget(target))
	{
		throw Diagnostics::Error("Shader backend '" + selectedName + "' does not support target '" + GetShaderTargetName(target) + "'.");
	}

	return std::string(backend.Name);
}
