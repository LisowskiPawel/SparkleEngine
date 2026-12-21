#include "Scene/Materials/MaterialData.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"

MaterialGpuHandle::operator bool() const noexcept
{
	return Index != UINT32_MAX && Generation != 0u;
}

bool MaterialGpuHandle::operator==(const MaterialGpuHandle&) const noexcept = default;

MaterialData MaterialData::FromDesc(const MaterialDesc& desc)
{
	const auto& properties = desc.properties;
	MaterialData mat = {};
	mat.shaderData.BaseColor = properties.baseColor;
	mat.shaderData.Metallic = properties.metallic;
	mat.shaderData.Roughness = properties.roughness;
	mat.shaderData.F0 = properties.f0;
	mat.shaderData.SubsurfaceColor = properties.subsurfaceColor;
	mat.shaderData.SubsurfaceStrength = properties.subsurfaceStrength;
	mat.shaderData.EmissiveColor = properties.emissiveColor;
	mat.shaderData.AlphaMode = static_cast<std::uint32_t>(properties.alphaMode);
	mat.shaderData.AlphaCutoff = properties.alphaCutoff;
	const auto& emissive = properties.emissiveColor;
	const bool bEmissive = emissive.x > 0.0f || emissive.y > 0.0f || emissive.z > 0.0f;
	mat.shaderData.Flags = bEmissive ? MaterialShaderFlags::Emissive : 0u;
	mat.bDoubleSided = properties.doubleSided != 0;

	return mat;
}
