// Owns the stored form of a material asset.

#include "Assets/Public/Cooked/CookedAssets.h"

#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Cooked/CookedFormat.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <algorithm>
#include <format>
#include <utility>

namespace Assets
{
	static constexpr std::uint32_t kMaterialMagic = 0x4C54414Du; // MATL
	static constexpr std::size_t kTextureReferenceRecordBytes = 2 * sizeof(std::uint32_t) + sizeof(TextureCoordinateMapping);

	static_assert(sizeof(TextureCoordinateMapping) == 36);

	static MaterialProperties ReadProperties(Files::BinarySpanReader& reader)
	{
		MaterialProperties properties;
		properties.alphaMode = reader.Read<AlphaMode>();
		properties.baseColor = reader.Read<DirectX::XMFLOAT4>();
		properties.metallic = reader.Read<float>();
		properties.roughness = reader.Read<float>();
		properties.f0 = reader.Read<float>();
		properties.subsurfaceColor = reader.Read<DirectX::XMFLOAT3>();
		properties.subsurfaceStrength = reader.Read<float>();
		properties.transmission = reader.Read<float>();
		properties.diffuseTransmission = reader.Read<float>();
		properties.bThinWalled = reader.Read<std::uint32_t>() != 0;
		properties.attenuationColor = reader.Read<DirectX::XMFLOAT3>();
		properties.attenuationDistance = reader.Read<float>();
		properties.nestedPriority = reader.Read<std::uint32_t>();
		properties.alphaCutoff = reader.Read<float>();
		properties.emissiveColor = reader.Read<DirectX::XMFLOAT3>();
		properties.bDoubleSided = reader.Read<std::uint32_t>() != 0;
		if (properties.alphaMode > AlphaMode::Blend)
		{
			throw Diagnostics::Error(std::format("Cooked material contains unknown alpha mode {}", static_cast<std::uint32_t>(properties.alphaMode)));
		}

		return properties;
	}

	static void WriteProperties(Files::BinaryFileWriter& output, const MaterialProperties& properties)
	{
		output.WriteValue(properties.alphaMode);
		output.WriteValue(properties.baseColor);
		output.WriteValue(properties.metallic);
		output.WriteValue(properties.roughness);
		output.WriteValue(properties.f0);
		output.WriteValue(properties.subsurfaceColor);
		output.WriteValue(properties.subsurfaceStrength);
		output.WriteValue(properties.transmission);
		output.WriteValue(properties.diffuseTransmission);
		output.WriteValue(std::uint32_t{properties.bThinWalled});
		output.WriteValue(properties.attenuationColor);
		output.WriteValue(properties.attenuationDistance);
		output.WriteValue(properties.nestedPriority);
		output.WriteValue(properties.alphaCutoff);
		output.WriteValue(properties.emissiveColor);
		output.WriteValue(std::uint32_t{properties.bDoubleSided});
	}

	// A later reference replaces an earlier one of the same group; groups a material cannot sample are dropped.
	static void AddTextureReference(MaterialDesc& material, MaterialTextureReference&& reference)
	{
		const TextureGroup group = reference.textureGroup;
		if (reference.texturePath.empty())
		{
			throw Diagnostics::Error(std::format("Cooked material contains an empty texture path for group {}", static_cast<std::uint32_t>(group)));
		}
		if (group < TextureGroup::Diffuse || group > TextureGroup::Transmission)
		{
			return;
		}

		const auto existing = std::ranges::find(material.textureReferences, group, &MaterialTextureReference::textureGroup);
		if (existing != material.textureReferences.end())
		{
			*existing = std::move(reference);
		}
		else
		{
			material.textureReferences.push_back(std::move(reference));
		}
	}

	MaterialDesc ReadMaterial(std::span<const std::uint8_t> bytes)
	{
		Files::BinarySpanReader reader(bytes);
		RequireMagic(reader, kMaterialMagic, "material");
		const auto count = reader.Read<std::uint32_t>();
		MaterialDesc material{.properties = ReadProperties(reader)};

		const std::span<const std::uint8_t> recordBytes = reader.ReadArrayBytes(count, kTextureReferenceRecordBytes);
		Files::BinarySpanReader records(recordBytes);
		material.textureReferences.reserve(count);
		for (std::uint32_t index = 0; index < count; ++index)
		{
			const auto pathByteCount = records.Read<std::uint32_t>();
			const auto group = records.Read<std::uint32_t>();
			const auto mapping = records.Read<TextureCoordinateMapping>();
			if (group > static_cast<std::uint32_t>(TextureGroup::HdrColor))
			{
				throw Diagnostics::Error(std::format("Cooked material contains unknown texture group {}", group));
			}

			MaterialTextureReference reference{.texturePath = reader.ReadString(pathByteCount), .textureGroup = static_cast<TextureGroup>(group), .mapping = mapping};
			AddTextureReference(material, std::move(reference));
		}

		if (reader.GetRemainingByteCount() != 0)
		{
			throw Diagnostics::Error("Cooked material asset contains unexpected trailing bytes");
		}

		return material;
	}

	void WriteMaterial(const std::filesystem::path& path, const MaterialDesc& material)
	{
		Files::BinaryFileWriter output(path);
		output.WriteValue(kMaterialMagic);
		output.WriteValue(GetCount(material.textureReferences.size(), "material"));
		WriteProperties(output, material.properties);
		for (const MaterialTextureReference& reference : material.textureReferences)
		{
			output.WriteValue(GetCount(reference.texturePath.size(), "material texture path"));
			output.WriteValue(static_cast<std::uint32_t>(reference.textureGroup));
			output.WriteValue(reference.mapping);
		}
		for (const MaterialTextureReference& reference : material.textureReferences)
		{
			output.WriteBytes(reference.texturePath.data(), reference.texturePath.size());
		}
		output.Close();
	}
}
