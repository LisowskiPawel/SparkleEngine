#include "Assets/Public/Cooked/MaterialAssetLoader.h"

#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Cooked/CookedMaterialAsset.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"

#include <algorithm>
#include <format>
#include <utility>

namespace Assets
{
	MaterialDesc MaterialAssetLoader::Decode(std::span<const std::uint8_t> bytes, CookedAssetAllocationBudget& budget)
	{
		Files::BinarySpanReader reader(bytes);
		const auto header = reader.Read<CookedMaterialAssetHeader>();
		if (!header.fileHeader.HasMagic(kCookedMaterialAssetMagic))
		{
			throw Diagnostics::Error("Invalid cooked material asset header");
		}

		if (header.alphaMode > AlphaMode::Blend)
		{
			throw Diagnostics::Error(std::format("Cooked material contains unknown alpha mode {}", static_cast<std::uint32_t>(header.alphaMode)));
		}

		MaterialDesc material{
			.baseColor = header.baseColor,
			.metallic = header.metallic,
			.roughness = header.roughness,
			.f0 = header.f0,
			.subsurfaceColor = header.subsurfaceColor,
			.subsurfaceStrength = header.subsurfaceStrength,
			.emissiveColor = header.emissiveColor,
			.alphaMode = header.alphaMode,
			.alphaCutoff = header.alphaCutoff,
			.bDoubleSided = header.doubleSided != 0
		};
		budget.ReserveArray<CookedTextureReferenceRecord>(header.textureReferenceCount);
		const auto records = reader.ReadArray<CookedTextureReferenceRecord>(header.textureReferenceCount);
		budget.ReserveArray<CookedTextureReference>(records.size());
		material.textureReferences.reserve(records.size());
		for (const CookedTextureReferenceRecord& record : records)
		{
			budget.Reserve(record.texturePathByteCount);
			CookedTextureReference reference{.texturePath = reader.ReadString(record.texturePathByteCount), .textureGroup = record.textureGroup, .mapping = record.mapping};
			if (reference.texturePath.empty())
			{
				throw Diagnostics::Error(std::format("Cooked material contains an empty texture path for group {}", static_cast<std::uint32_t>(record.textureGroup)));
			}
			if (record.textureGroup < TextureGroup::Diffuse || record.textureGroup > TextureGroup::SubsurfaceStrength)
			{
				continue;
			}

			const auto existing = std::ranges::find(material.textureReferences, record.textureGroup, &CookedTextureReference::textureGroup);
			if (existing != material.textureReferences.end())
			{
				*existing = std::move(reference);
			}
			else
			{
				material.textureReferences.push_back(std::move(reference));
			}
		}

		if (reader.GetRemainingByteCount() != 0)
		{
			throw Diagnostics::Error("Cooked material asset contains unexpected trailing bytes");
		}

		return material;
	}
}
