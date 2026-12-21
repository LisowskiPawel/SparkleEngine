#pragma once

#include "RHI/Public/ShaderParameters/PassParameterLayout.h"
#include "RHI/Public/Shaders/Authoring/GlobalShader.h"

#include <optional>
#include <vector>

struct ShaderContract final
{
	const ShaderRegistrationDesc& Registration;
	std::optional<ShaderParameterStructDescriptor> parameterStruct;
	PassParameterLayout parameterLayout;

	ShaderTypeId GetTypeId() const noexcept { return Registration.TypeId; }
};

using ShaderContractCatalog = std::vector<ShaderContract>;
