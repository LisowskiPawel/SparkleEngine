#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterSemantics.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

enum class ShaderStageVisibility : std::uint16_t
{
	None = 0,
	Vertex = 1 << 0,
	Pixel = 1 << 1,
	Compute = 1 << 2,
	RayTracing = 1 << 3,
	AllGraphics = (1 << 0) | (1 << 1),
	All = (1 << 4) - 1,
};

SPARKLE_RHI_API ShaderStageVisibility operator|(ShaderStageVisibility lhs, ShaderStageVisibility rhs) noexcept;
SPARKLE_RHI_API ShaderStageVisibility operator&(ShaderStageVisibility lhs, ShaderStageVisibility rhs) noexcept;
SPARKLE_RHI_API ShaderStageVisibility& operator|=(ShaderStageVisibility& lhs, ShaderStageVisibility rhs) noexcept;

struct ShaderParameterDesc
{
	std::string Name;
	ShaderParameterSemanticKind Kind = ShaderParameterSemanticKind::ReadTexture;
	ShaderParameterResourceDomain ResourceDomain = ShaderParameterResourceDomain::None;
	ShaderParameterAccess Access = ShaderParameterAccess::None;
	ShaderStageVisibility Visibility = ShaderStageVisibility::All;
	RhiSamplerDesc Sampler;
	std::uint32_t ArrayCount = 1;
	std::uint32_t ValueSizeInBytes = 0;
	std::uint64_t ValueLayoutHash = 0;
};

class SPARKLE_RHI_API ShaderParameterLayout final
{
public:
	ShaderParameterLayout();
	explicit ShaderParameterLayout(const char* debugName);

	const std::string& GetDebugName() const noexcept { return m_debugName; }

	std::size_t GetParameterCount() const noexcept { return m_parameters.size(); }

	const std::vector<ShaderParameterDesc>& GetParameters() const noexcept { return m_parameters; }

	const ShaderParameterDesc* FindParameter(std::string_view name) const noexcept;
	bool MatchesDynamicParameters(const ShaderParameterLayout& other) const noexcept;

	std::uint32_t AddParameter(ShaderParameterDesc parameter);

private:
	std::string m_debugName;
	std::vector<ShaderParameterDesc> m_parameters;
};
