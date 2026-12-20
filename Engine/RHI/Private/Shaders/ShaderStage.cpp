#include "PCH.h"

#include "Shaders/ShaderStage.h"

#include <iterator>
#include <cstddef>

namespace ShaderStageFormatting
{
	struct ShaderStageDescription final
	{
		ShaderStageMask Mask;
		const char* Prefix;
		const char* Label;
	};

	constexpr ShaderStageDescription Stages[] = {
	    {ShaderStageMask::Vertex, "vs", "Vertex"},
	    {ShaderStageMask::Pixel, "ps", "Pixel"},
	    {ShaderStageMask::Geometry, "gs", "Geometry"},
	    {ShaderStageMask::Hull, "hs", "Hull"},
	    {ShaderStageMask::Domain, "ds", "Domain"},
	    {ShaderStageMask::Compute, "cs", "Compute"},
	    {ShaderStageMask::RayGeneration, "rgs", "RayGeneration"},
	    {ShaderStageMask::Miss, "miss", "Miss"},
	    {ShaderStageMask::ClosestHit, "chs", "ClosestHit"},
	    {ShaderStageMask::AnyHit, "ahs", "AnyHit"},
	    {ShaderStageMask::Intersection, "is", "Intersection"},
	    {ShaderStageMask::Callable, "callable", "Callable"},
	};
	static_assert(std::size(Stages) == static_cast<std::size_t>(ShaderStage::Count));
}

ShaderStageMask operator|(ShaderStageMask lhs, ShaderStageMask rhs) noexcept
{
	return static_cast<ShaderStageMask>(static_cast<std::uint16_t>(lhs) | static_cast<std::uint16_t>(rhs));
}

ShaderStageMask operator&(ShaderStageMask lhs, ShaderStageMask rhs) noexcept
{
	return static_cast<ShaderStageMask>(static_cast<std::uint16_t>(lhs) & static_cast<std::uint16_t>(rhs));
}

ShaderStageMask& operator|=(ShaderStageMask& lhs, ShaderStageMask rhs) noexcept
{
	lhs = lhs | rhs;
	return lhs;
}

bool HasAnyShaderStageMask(ShaderStageMask value, ShaderStageMask flags) noexcept
{
	return static_cast<std::uint16_t>(value & flags) != 0;
}

ShaderStageMask ToShaderStageMask(ShaderStage stage) noexcept
{
	const auto index = static_cast<std::size_t>(stage);
	return index < std::size(ShaderStageFormatting::Stages) ? ShaderStageFormatting::Stages[index].Mask : ShaderStageMask::None;
}

bool IsRayTracingShaderStage(ShaderStage stage) noexcept
{
	return stage >= ShaderStage::RayGeneration && stage <= ShaderStage::Callable;
}

const char* GetShaderStagePrefix(ShaderStage stage) noexcept
{
	const auto index = static_cast<std::size_t>(stage);
	return index < std::size(ShaderStageFormatting::Stages) ? ShaderStageFormatting::Stages[index].Prefix : "lib";
}

std::string FormatShaderStageMask(ShaderStageMask mask)
{
	if (mask == ShaderStageMask::None)
	{
		return "None";
	}

	std::string result;
	for (const auto& stage : ShaderStageFormatting::Stages)
	{
		if (!HasAnyShaderStageMask(mask, stage.Mask))
		{
			continue;
		}
		if (!result.empty())
		{
			result += '|';
		}
		result += stage.Label;
	}
	return result.empty() ? "None" : result;
}
