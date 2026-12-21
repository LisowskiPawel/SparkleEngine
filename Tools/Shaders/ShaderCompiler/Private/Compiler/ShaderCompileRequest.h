#pragma once

#include "Contracts/ShaderContractCatalog.h"
#include "Cooking/ShaderCookSettings.h"

#include <span>
#include <string>

struct ShaderDescriptorBindingRemap final
{
	bool operator==(const ShaderDescriptorBindingRemap&) const = default;

	std::string Name;
	std::uint32_t Set = 0;
	std::uint32_t Binding = 0;
};

// A target borrows the shader contract, cook settings and binding assignment for its plan.
struct ShaderCompileRequest final
{
	const ShaderContract& Shader;
	const ShaderCookSettings& Settings;
	std::string VirtualSourcePath;
	ShaderTarget Target;
	ShaderFeatureFlags CompilerFeatures;
	std::span<const ShaderDescriptorBindingRemap> DescriptorBindingRemaps;
};
