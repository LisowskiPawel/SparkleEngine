#pragma once

#include <cstdint>
#include <iterator>

enum class ShaderBinaryFormat : std::uint8_t
{
	Dxil = 0,
	SpirV = 1,
};

enum class ShaderTarget : std::uint16_t
{
	DxilSm60 = 0,
	DxilSm61,
	DxilSm62,
	DxilSm63,
	DxilSm64,
	DxilSm65,
	DxilSm66,
	DxilSm67,
	SpirV14,
	SpirV15,
	SpirV16,
};

constexpr ShaderTarget kDefaultShaderTarget = ShaderTarget::DxilSm66;

constexpr bool IsDxilTarget(ShaderTarget target) noexcept
{
	return target >= ShaderTarget::DxilSm60 && target <= ShaderTarget::DxilSm67;
}

constexpr bool IsSpirVTarget(ShaderTarget target) noexcept
{
	return target >= ShaderTarget::SpirV14 && target <= ShaderTarget::SpirV16;
}

constexpr bool IsShaderTarget(ShaderTarget target) noexcept
{
	return IsDxilTarget(target) || IsSpirVTarget(target);
}

constexpr const char* GetShaderTargetName(ShaderTarget target) noexcept
{
	constexpr const char* names[] = {"DxilSm60", "DxilSm61", "DxilSm62", "DxilSm63", "DxilSm64", "DxilSm65", "DxilSm66", "DxilSm67", "SpirV14", "SpirV15", "SpirV16"};
	static_assert(std::size(names) == static_cast<std::uint16_t>(ShaderTarget::SpirV16) + 1);
	const auto index = static_cast<std::uint16_t>(target);
	return index < std::size(names) ? names[index] : "Unknown";
}

constexpr ShaderBinaryFormat GetShaderBinaryFormat(ShaderTarget target) noexcept
{
	return IsDxilTarget(target) ? ShaderBinaryFormat::Dxil : ShaderBinaryFormat::SpirV;
}

constexpr ShaderTarget GetRuntimeShaderTarget(ShaderBinaryFormat format) noexcept
{
	return format == ShaderBinaryFormat::Dxil ? ShaderTarget::DxilSm66 : ShaderTarget::SpirV16;
}

constexpr const char* ShaderBinaryFormatToString(ShaderBinaryFormat format) noexcept
{
	return format == ShaderBinaryFormat::Dxil ? "DXIL" : "SPIR-V";
}
