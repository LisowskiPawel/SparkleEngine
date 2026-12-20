#pragma once

#include "RHI/Public/Shaders/ShaderTarget.h"
#include "RHI/Public/Shaders/ShaderMap.h"
#include "RHI/Public/Shaders/Authoring/ShaderParameterStruct.h"
#include "RHI/Public/Shaders/ShaderStage.h"

#include <optional>
#include <string>
#include <vector>

struct ShaderDescriptorBindingRemap final
{
	bool operator==(const ShaderDescriptorBindingRemap&) const = default;

	std::string Name;
	std::uint32_t Set = 0;
	std::uint32_t Binding = 0;
};

// Complete immutable input for one shader type and target compilation.
struct ShaderCompileRequest final
{
	ShaderTypeId ShaderType = 0;
	std::string ShaderTypeName;
	std::string VirtualSourcePath;
	std::string SourceCode;
	std::string EntryPoint;
	ShaderStage Stage = ShaderStage::Count;
	ShaderTarget Target = kDefaultShaderTarget;
	ShaderFeatureFlags CompilerFeatures = ShaderFeatureFlags::None;
	std::optional<ShaderParameterStructDescriptor> ParameterStruct;

	bool bEnableDebugInfo = false;
	bool bEnableOptimizations = true;
	bool bTreatWarningsAsErrors = true;
	bool bStripDebugInfo = true;

	std::vector<ShaderDescriptorBindingRemap> DescriptorBindingRemaps;
};
