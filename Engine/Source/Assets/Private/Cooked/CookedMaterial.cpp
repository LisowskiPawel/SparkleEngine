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
	static constexpr std::uint32_t kMaterialMagic = 0x3254414Du; // MAT2
	static constexpr std::size_t kTextureReferenceRecordBytes = 2 * sizeof(std::uint32_t) + sizeof(TextureCoordinateMapping);

	static_assert(sizeof(TextureCoordinateMapping) == 36);

	static MaterialProperties ReadProperties(Files::BinarySpanReader& reader)
	{
		MaterialProperties properties;
		properties.AlphaMode = reader.Read<AlphaMode>();
		properties.BaseColor = reader.Read<DirectX::XMFLOAT4>();
		properties.Metallic = reader.Read<float>();
		properties.Roughness = reader.Read<float>();
		properties.F0 = reader.Read<float>();
		properties.SubsurfaceColor = reader.Read<DirectX::XMFLOAT3>();
		properties.SubsurfaceStrength = reader.Read<float>();
		properties.TransmissionFactor = reader.Read<float>();
		properties.bThinWalled = reader.Read<std::uint32_t>() != 0;
		properties.AlphaCutoff = reader.Read<float>();
		properties.EmissiveColor = reader.Read<DirectX::XMFLOAT3>();
		properties.bDoubleSided = reader.Read<std::uint32_t>() != 0;

		const bool bAlphaModeAboveLimit = properties.AlphaMode > AlphaMode::Blend;
		if (bAlphaModeAboveLimit)
		{
			const std::string message = std::format("Cooked material contains unknown alpha mode {}", static_cast<std::uint32_t>(properties.AlphaMode));
			throw Diagnostics::Error(message);
		}

		return properties;
	}

	static void WriteProperties(Files::BinaryFileWriter& output, const MaterialProperties& properties)
	{
		output.WriteValue(properties.AlphaMode);
		output.WriteValue(properties.BaseColor);
		output.WriteValue(properties.Metallic);
		output.WriteValue(properties.Roughness);
		output.WriteValue(properties.F0);
		output.WriteValue(properties.SubsurfaceColor);
		output.WriteValue(properties.SubsurfaceStrength);
		output.WriteValue(properties.TransmissionFactor);
		output.WriteValue(std::uint32_t{properties.bThinWalled});
		output.WriteValue(properties.AlphaCutoff);
		output.WriteValue(properties.EmissiveColor);
		output.WriteValue(std::uint32_t{properties.bDoubleSided});
	}

	// A later reference replaces an earlier one of the same group; groups a material cannot sample are dropped.
	static void AddTextureReference(MaterialDesc& material, MaterialTextureReference&& reference)
	{
		const TextureGroup group = reference.TextureGroup;
		const bool bTexturePathEmpty = reference.TexturePath.empty();
		if (bTexturePathEmpty)
		{
			const std::string message = std::format("Cooked material contains an empty texture path for group {}", static_cast<std::uint32_t>(group));
			throw Diagnostics::Error(message);
		}

		const bool bInvalidGroup = group < TextureGroup::Diffuse || group > TextureGroup::Transmission;
		if (bInvalidGroup)
		{
			return;
		}

		const auto existing = std::ranges::find(material.TextureReferences, group, &MaterialTextureReference::TextureGroup);
		const bool bFoundExisting = existing != material.TextureReferences.end();
		if (bFoundExisting)
		{
			*existing = std::move(reference);
		}
		else
		{
			material.TextureReferences.push_back(std::move(reference));
		}
	}

	MaterialDesc ReadMaterial(std::span<const std::uint8_t> bytes)
	{
		Files::BinarySpanReader reader(bytes);
		RequireMagic(reader, kMaterialMagic, "material");
		const auto count = reader.Read<std::uint32_t>();
		MaterialDesc material{.Properties = ReadProperties(reader)};

		const std::span<const std::uint8_t> recordBytes = reader.ReadArrayBytes(count, kTextureReferenceRecordBytes);
		Files::BinarySpanReader records(recordBytes);
		material.TextureReferences.reserve(count);
		for (std::uint32_t index = 0; index < count; ++index)
		{
			const auto pathByteCount = records.Read<std::uint32_t>();
			const auto group = records.Read<std::uint32_t>();
			const auto mapping = records.Read<TextureCoordinateMapping>();
			const bool bGroupAboveLimit = group > static_cast<std::uint32_t>(TextureGroup::HdrColor);
			if (bGroupAboveLimit)
			{
				const std::string message = std::format("Cooked material contains unknown texture group {}", group);
				throw Diagnostics::Error(message);
			}

			MaterialTextureReference reference{.TexturePath = reader.ReadString(pathByteCount), .TextureGroup = static_cast<TextureGroup>(group), .Mapping = mapping};
			AddTextureReference(material, std::move(reference));
		}

		const bool bHasTrailingBytes = reader.GetRemainingByteCount() != 0;
		if (bHasTrailingBytes)
		{
			throw Diagnostics::Error("Cooked material asset contains unexpected trailing bytes");
		}

		return material;
	}

	void WriteMaterial(const std::filesystem::path& path, const MaterialDesc& material)
	{
		Files::BinaryFileWriter output(path);
		output.WriteValue(kMaterialMagic);
		const auto textureReferenceCount = GetCount(material.TextureReferences.size(), "material");
		output.WriteValue(textureReferenceCount);
		WriteProperties(output, material.Properties);

		for (const MaterialTextureReference& reference : material.TextureReferences)
		{
			const auto texturePathCount = GetCount(reference.TexturePath.size(), "material texture path");
			output.WriteValue(texturePathCount);
			output.WriteValue(static_cast<std::uint32_t>(reference.TextureGroup));
			output.WriteValue(reference.Mapping);
		}

		for (const MaterialTextureReference& reference : material.TextureReferences)
		{
			auto* const texturePathData = reference.TexturePath.data();
			const auto texturePathLength = reference.TexturePath.size();
			output.WriteBytes(texturePathData, texturePathLength);
		}

		output.Close();
	}
}
