#include "Scene/Materials/MaterialData.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"

MaterialGpuHandle::operator bool() const noexcept
{
	return Index != UINT32_MAX && Generation != 0u;
}

bool MaterialGpuHandle::operator==(const MaterialGpuHandle&) const noexcept = default;

MaterialData MaterialData::FromDesc(const MaterialDesc& desc)
{
	MaterialData mat = {};
	mat.shaderData.BaseColor = desc.baseColor;
	mat.shaderData.Metallic = desc.metallic;
	mat.shaderData.Roughness = desc.roughness;
	mat.shaderData.F0 = desc.f0;
	mat.shaderData.SubsurfaceColor = desc.subsurfaceColor;
	mat.shaderData.SubsurfaceStrength = desc.subsurfaceStrength;
	mat.shaderData.EmissiveColor = desc.emissiveColor;
	mat.shaderData.AlphaMode = static_cast<std::uint32_t>(desc.alphaMode);
	mat.shaderData.AlphaCutoff = desc.alphaCutoff;
	const auto& emissive = desc.emissiveColor;
	const bool bEmissive = emissive.x > 0.0f || emissive.y > 0.0f || emissive.z > 0.0f;
	mat.shaderData.Flags = bEmissive ? MaterialShaderFlags::Emissive : 0u;
	mat.bDoubleSided = desc.bDoubleSided;

	return mat;
}
