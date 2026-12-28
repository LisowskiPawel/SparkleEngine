// The admitted shader catalog: every registered shader whose contract is valid, with the parameters it binds.

#pragma once

#include "RHI/Public/Shaders/Parameters/ShaderParameterDesc.h"
#include "RHI/Public/Shaders/GlobalShader.h"

#include <vector>

struct ShaderContract final
{
	const ShaderRegistrationDesc& Registration;
	const ShaderParameterStructDesc* ParameterStruct = nullptr;
	std::vector<ShaderParameterDesc> Parameters;

	ShaderTypeId GetTypeId() const noexcept { return Registration.TypeId; }
};

// Validated registrations in shader type order.
using ShaderContractCatalog = std::vector<ShaderContract>;

ShaderContractCatalog BuildShaderContractCatalog();
