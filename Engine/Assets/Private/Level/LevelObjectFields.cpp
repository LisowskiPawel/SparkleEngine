#include "Level/LevelSections.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Level/LevelTextFields.h"

#include <algorithm>
#include <charconv>
#include <ostream>
#include <span>

namespace LevelParsing
{
	std::uint32_t ParseSourceRecord(std::string_view text)
	{
		std::uint32_t index = 0;
		const auto result = std::from_chars(text.data(), text.data() + text.size(), index);
		if (result.ec != std::errc{} || result.ptr != text.data() + text.size())
		{
			throw Diagnostics::Error("Invalid cooked scene source record.");
		}
		return index;
	}

	static Transform ReadObjectTransform(std::span<const std::string_view> values)
	{
		const auto translation = ParseFloat3(values[0], "object translation");
		const auto rotation = ParseFloat3(values[1], "object rotation");
		const auto scale = ParseFloat3(values[2], "object scale");
		const Transform transform(translation, rotation, scale);
		const auto inverse = DirectX::XMMatrixInverse(nullptr, transform.GetWorldMatrix());
		const bool bFiniteInverse = !DirectX::XMMatrixIsNaN(inverse) && !DirectX::XMMatrixIsInfinite(inverse);
		if (!bFiniteInverse)
		{
			throw Diagnostics::Error("Scene object transform must have a finite inverse.");
		}
		return transform;
	}

	static Assets::CookedAssetId ParseObjectAssetId(std::string_view text, std::string_view field)
	{
		Assets::CookedAssetId id;
		if (text.size() != 16 || !Formatting::TryParseHexUInt64(text, id))
		{
			throw Diagnostics::Error("Invalid scene object " + std::string(field) + " identity.");
		}
		return id;
	}

	static LevelObjectOverride ParseLevelObject(std::string_view identity, std::string_view fields)
	{
		const auto key = Strings::Split(identity, ':');
		const auto values = Strings::Split(fields, '|');
		if (key.size() != 4 || values.size() != 5)
		{
			throw Diagnostics::Error("Scene object needs a source instance, node, record and mesh asset, followed by transform, visibility and material.");
		}
		const auto instance = ParseObjectAssetId(key[0], "source instance");
		const auto mesh = ParseObjectAssetId(key[3], "mesh asset");
		if (instance == 0 || mesh == Assets::InvalidCookedAssetId)
		{
			throw Diagnostics::Error("Scene object requires nonzero source instance and mesh identities.");
		}

		return {
			.SourceInstance = instance,
			.SourceNode = ParseSourceRecord(key[1]),
			.SourceRecord = ParseSourceRecord(key[2]),
			.MeshAssetId = mesh,
			.LocalTransform = ReadObjectTransform(values),
			.Material = ParseObjectAssetId(values[4], "material"),
			.bVisible = ParseBool(values[3], "object visibility"),
		};
	}

	void ParseObjectField(std::string_view key, std::string_view value, LevelDesc& description)
	{
		constexpr std::size_t MaximumLevelObjects = 1u << 20u;
		if (description.objects.size() == MaximumLevelObjects)
		{
			throw Diagnostics::Error("Level exceeds its scene object override count.");
		}
		description.objects.push_back(ParseLevelObject(key, value));
	}

	void ValidateLevelObjects(LevelDesc& description)
	{
		const bool bOverridesScene = description.sceneCamera || !description.bImportSceneLights;
		const bool bRequiresScene = bOverridesScene || !description.objects.empty();
		if (bRequiresScene && description.sceneAsset.empty())
		{
			throw Diagnostics::Error("Scene overrides require a cooked scene asset.");
		}
		std::ranges::sort(description.objects, {}, &LevelObjectOverride::SourceRecord);
		if (std::ranges::adjacent_find(description.objects, {}, &LevelObjectOverride::SourceRecord) != description.objects.end())
		{
			throw Diagnostics::Error("Duplicate cooked scene object record.");
		}
	}

	void WriteLevelObjects(std::ostream& output, const LevelDesc& description)
	{
		if (description.objects.empty())
		{
			return;
		}
		output << "[Objects]\n";
		for (const LevelObjectOverride& object : description.objects)
		{
			output << Formatting::FormatHexUInt64(object.SourceInstance) << ':' << object.SourceNode << ':' << object.SourceRecord << ':' << Formatting::FormatHexUInt64(object.MeshAssetId) << " = ";
			WriteValue(output, object.LocalTransform.GetTranslation(), ",");
			output << '|';
			WriteValue(output, object.LocalTransform.GetRotationEuler(), ",");
			output << '|';
			WriteValue(output, object.LocalTransform.GetScale(), ",");
			output << '|' << (object.bVisible ? "true" : "false") << '|' << Formatting::FormatHexUInt64(object.Material) << '\n';
		}
		output << '\n';
	}
}
