#pragma once

#include "RHI/Public/ShaderParameters/PassParameterLayout.h"
#include "RHI/Public/Shaders/Authoring/GlobalShader.h"

#include <vector>

struct ShaderContract final
{
	const ShaderRegistrationDesc& Registration;
	const ShaderParameterStructDescriptor* parameterStruct = nullptr;
	PassParameterLayout parameterLayout;

	ShaderTypeId GetTypeId() const noexcept { return Registration.TypeId; }
};

// Validated registrations in shader type order.
using ShaderContractCatalog = std::vector<ShaderContract>;

ShaderContractCatalog BuildShaderContractCatalog();
