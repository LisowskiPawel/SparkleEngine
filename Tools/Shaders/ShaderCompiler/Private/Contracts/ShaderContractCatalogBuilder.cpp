#include "Contracts/ShaderContractCatalogBuilder.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Contracts/ShaderContractCatalog.h"
#include "Shaders/ShaderParameterLayoutBuilder.h"

#include <format>
#include <utility>

ShaderContractCatalog BuildShaderContractCatalog()
{
	ShaderContractCatalog catalog;
	const auto registrations = GlobalShaderRegistry::GetRegistrations();
	catalog.reserve(registrations.size());
	const ShaderRegistrationDesc* previous = nullptr;
	for (const ShaderRegistrationDesc& registration : registrations)
	{
		const bool bSameId = previous && previous->TypeId == registration.TypeId;
		if (bSameId && previous->ShaderName != registration.ShaderName)
		{
			throw Diagnostics::Error(std::format("Shader type id collision between '{}' and '{}'.", previous->ShaderName, registration.ShaderName));
		}
		ShaderContract shader{.Registration = registration};
		if (registration.BuildParameterStructDescriptor != nullptr)
		{
			shader.parameterStruct = registration.BuildParameterStructDescriptor();
			shader.parameterLayout = BuildShaderParameterLayout(registration);
		}
		catalog.push_back(std::move(shader));
		previous = &registration;
	}

	return catalog;
}
