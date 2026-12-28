// Holds every shader type that the program declares.

#include "RHI/Public/Shaders/GlobalShader.h"

#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <utility>
#include <vector>

static std::vector<ShaderRegistrationDesc>& MutableGlobalShaderRegistrations()
{
	static std::vector<ShaderRegistrationDesc> registrations;
	return registrations;
}

static const std::vector<ShaderRegistrationDesc>& GlobalShaderRegistrationSnapshot() noexcept
{
	static const std::vector<ShaderRegistrationDesc> registrations = []
	{
		auto& startup = MutableGlobalShaderRegistrations();
		std::ranges::sort(startup, {}, &ShaderRegistrationDesc::TypeId);
		return std::move(startup);
	}();

	return registrations;
}

void GlobalShaderRegistry::Register(ShaderRegistrationDesc desc)
{
	MutableGlobalShaderRegistrations().push_back(desc);
}

std::span<const ShaderRegistrationDesc> GlobalShaderRegistry::GetRegistrations() noexcept
{
	const auto& registrations = GlobalShaderRegistrationSnapshot();
	return registrations;
}

const ShaderRegistrationDesc& GlobalShaderRegistry::RequireById(ShaderTypeId shaderType)
{
	const std::span<const ShaderRegistrationDesc> registrations = GetRegistrations();
	const auto found = std::ranges::lower_bound(registrations, shaderType, {}, &ShaderRegistrationDesc::TypeId);
	const bool bMissingRegistration = found == registrations.end() || found->TypeId != shaderType;
	if (bMissingRegistration)
	{
		throw Diagnostics::Error("No registered shader has the requested type ID.");
	}

	return *found;
}

const ShaderRegistrationDesc* GlobalShaderRegistry::FindByType(const std::type_info& shaderType) noexcept
{
	const std::span<const ShaderRegistrationDesc> registrations = GetRegistrations();
	const auto found = std::ranges::find_if(
		registrations,
		[&shaderType](const ShaderRegistrationDesc& candidate)
		{
			const bool bMatches = candidate.ShaderType != nullptr && *candidate.ShaderType == shaderType;
			return bMatches;
		});
	const auto byType = found != registrations.end() ? &*found : nullptr;
	return byType;
}
