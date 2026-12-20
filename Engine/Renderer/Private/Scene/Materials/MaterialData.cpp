#include "Scene/Materials/MaterialData.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"

#include <cmath>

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

	auto setTexture = [&mat, &desc](TextureGroup textureGroup, std::uint32_t slot)
	{
		if (const Assets::CookedTextureReference* texture = desc.FindTextureReference(textureGroup))
		{
			mat.shaderData.TextureFlags |= GetTextureGroupFlag(textureGroup);
			const float cosine = std::cos(texture->mapping.Rotation);
			const float sine = std::sin(texture->mapping.Rotation);
			mat.shaderData.TextureMappings[slot] = MaterialTextureMappingData{
				.UvLinear = {cosine * texture->mapping.Scale.x, -sine * texture->mapping.Scale.y, sine * texture->mapping.Scale.x, cosine * texture->mapping.Scale.y},
				.UvOffset = texture->mapping.Offset,
				.Strength = texture->mapping.Strength,
				.AddressModes = static_cast<std::uint32_t>(texture->mapping.AddressU) | (static_cast<std::uint32_t>(texture->mapping.AddressV) << 2u)
			};
		}
	};

	setTexture(TextureGroup::Diffuse, MaterialTextureSlots::BaseColor);
	setTexture(TextureGroup::NormalMap, MaterialTextureSlots::Normal);
	setTexture(TextureGroup::Roughness, MaterialTextureSlots::Roughness);
	setTexture(TextureGroup::Metallic, MaterialTextureSlots::Metallic);
	setTexture(TextureGroup::AmbientOcclusion, MaterialTextureSlots::Occlusion);
	setTexture(TextureGroup::Emissive, MaterialTextureSlots::Emissive);
	setTexture(TextureGroup::SubsurfaceColor, MaterialTextureSlots::SubsurfaceColor);
	setTexture(TextureGroup::SubsurfaceStrength, MaterialTextureSlots::SubsurfaceStrength);

	return mat;
}
