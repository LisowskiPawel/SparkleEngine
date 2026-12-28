// Names the shader binaries that the cooker can produce and the APIs can consume.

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
	const bool bDxilTarget = target >= ShaderTarget::DxilSm60 && target <= ShaderTarget::DxilSm67;
	return bDxilTarget;
}

constexpr bool IsSpirVTarget(ShaderTarget target) noexcept
{
	const bool bSpirVTarget = target >= ShaderTarget::SpirV14 && target <= ShaderTarget::SpirV16;
	return bSpirVTarget;
}

constexpr bool IsShaderTarget(ShaderTarget target) noexcept
{
	const bool bShaderTarget = IsDxilTarget(target) || IsSpirVTarget(target);
	return bShaderTarget;
}

constexpr const char* GetShaderTargetName(ShaderTarget target) noexcept
{
	constexpr const char* names[] = {"DxilSm60", "DxilSm61", "DxilSm62", "DxilSm63", "DxilSm64", "DxilSm65", "DxilSm66", "DxilSm67", "SpirV14", "SpirV15", "SpirV16"};
	static_assert(std::size(names) == static_cast<std::uint16_t>(ShaderTarget::SpirV16) + 1);
	const auto index = static_cast<std::uint16_t>(target);
	const auto shaderTargetName = index < std::size(names) ? names[index] : "Unknown";
	return shaderTargetName;
}

constexpr ShaderBinaryFormat GetShaderBinaryFormat(ShaderTarget target) noexcept
{
	const auto shaderBinaryFormat = IsDxilTarget(target) ? ShaderBinaryFormat::Dxil : ShaderBinaryFormat::SpirV;
	return shaderBinaryFormat;
}

constexpr ShaderTarget GetRuntimeShaderTarget(ShaderBinaryFormat format) noexcept
{
	const auto runtimeShaderTarget = format == ShaderBinaryFormat::Dxil ? ShaderTarget::DxilSm66 : ShaderTarget::SpirV16;
	return runtimeShaderTarget;
}
