#include "PCH.h"

#include "Compiler/ShaderCompileProfile.h"

#include "RHI/Public/Shaders/ShaderStage.h"

#include <string>
#include <iterator>

const ShaderNativeTarget& GetShaderNativeTarget(ShaderTarget target) noexcept
{
	static constexpr ShaderNativeTarget targets[] = {
	    {"6_0", "1.3", 0x60u},
	    {"6_1", "1.3", 0x61u},
	    {"6_2", "1.3", 0x62u},
	    {"6_3", "1.3", 0x63u},
	    {"6_4", "1.3", 0x64u},
	    {"6_5", "1.3", 0x65u},
	    {"6_6", "1.3", 0x66u},
	    {"6_7", "1.3", 0x67u},
	    {"6_6", "1.1spirv1.4", 0x10400u},
	    {"6_6", "1.2", 0x10500u},
	    {"6_6", "1.3", 0x10600u}};
	static_assert(std::size(targets) == static_cast<std::uint16_t>(ShaderTarget::SpirV16) + 1);
	const auto index = static_cast<std::uint16_t>(IsShaderTarget(target) ? target : kDefaultShaderTarget);
	return targets[index];
}

std::string BuildShaderTargetProfile(const ShaderCompileRequest& request)
{
	std::string profile;
	profile.reserve(8);
	profile += request.UnitKind == ShaderCompileUnitKind::Library ? "lib" : GetShaderStagePrefix(request.Stage);
	profile += '_';
	profile += GetShaderNativeTarget(request.Target).ShaderModel;
	return profile;
}
