// Names the programmable stages of the GPU pipeline.

#include "PCH.h"

#include "RHI/Public/Shaders/ShaderStage.h"

#include <iterator>

namespace ShaderStageFormatting
{
	struct ShaderStageDescription final
	{
		ShaderStageMask Mask;
		const char* Prefix;
	};

	constexpr ShaderStageDescription Stages[] = {
		{ShaderStageMask::Vertex, "vs"},
		{ShaderStageMask::Pixel, "ps"},
		{ShaderStageMask::Geometry, "gs"},
		{ShaderStageMask::Hull, "hs"},
		{ShaderStageMask::Domain, "ds"},
		{ShaderStageMask::Compute, "cs"},
		{ShaderStageMask::RayGeneration, "rgs"},
		{ShaderStageMask::Miss, "miss"},
		{ShaderStageMask::ClosestHit, "chs"},
		{ShaderStageMask::AnyHit, "ahs"},
		{ShaderStageMask::Intersection, "is"},
		{ShaderStageMask::Callable, "callable"},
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
