// Loads and saves what an authored level changes on the objects of its scene.

#include "Level/LevelArchive.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <vector>

namespace LevelParsing
{
	static Assets::AssetId ParseAssetId(std::string_view text, std::string_view field)
	{
		Assets::AssetId id = Assets::InvalidAssetId;
		if (!Formatting::TryParseHexUInt64(text, id))
		{
			throw Diagnostics::Error(std::format("Invalid scene object {} identity.", field));
		}
		return id;
	}

	static void ReadObject(std::string_view identity, std::string_view fields, LevelDesc& level)
	{
		constexpr std::size_t MaximumLevelObjects = 1u << 20u;
		const std::vector<std::string_view> key = Strings::Split(identity, ':');
		const std::vector<std::string_view> values = Strings::Split(fields, '|');
		if (key.size() != 4 || values.size() != 5)
		{
			throw Diagnostics::Error("Scene object needs a source instance, node, record and mesh asset, followed by transform, visibility and material.");
		}
		if (level.objects.size() == MaximumLevelObjects)
		{
			throw Diagnostics::Error("Level exceeds its scene object override count.");
		}

		const LevelObjectOverride object{
			.SourceInstance = ParseAssetId(key[0], "source instance"),
			.SourceNode = ParseIndex(key[1], "cooked scene source node"),
			.SourceRecord = ParseIndex(key[2], "cooked scene source record"),
			.MeshAssetId = ParseAssetId(key[3], "mesh asset"),
			.LocalTransform = {ParseFloat3(values[0], "object translation"), ParseFloat3(values[1], "object rotation"), ParseFloat3(values[2], "object scale")},
			.Material = ParseAssetId(values[4], "material"),
			.bVisible = ParseBool(values[3], "object visibility"),
		};
		if (object.SourceInstance == 0 || object.MeshAssetId == Assets::InvalidAssetId)
		{
			throw Diagnostics::Error("Scene object requires nonzero source instance and mesh identities.");
		}

		const DirectX::XMMATRIX inverse = DirectX::XMMatrixInverse(nullptr, object.LocalTransform.GetWorldMatrix());
		if (DirectX::XMMatrixIsNaN(inverse) || DirectX::XMMatrixIsInfinite(inverse))
		{
			throw Diagnostics::Error("Scene object transform must have a finite inverse.");
		}
		level.objects.push_back(object);
	}

	void ValidateObjects(LevelDesc& level)
	{
		const bool bImportsWholeScene = level.bImportSceneCameras && level.bImportSceneLights;
		const bool bRequiresScene = !bImportsWholeScene || !level.objects.empty();
		if (bRequiresScene && level.sceneAsset.empty())
		{
			throw Diagnostics::Error("Scene overrides require a cooked scene asset.");
		}

		std::ranges::sort(level.objects, {}, &LevelObjectOverride::SourceRecord);
		if (std::ranges::adjacent_find(level.objects, {}, &LevelObjectOverride::SourceRecord) != level.objects.end())
		{
			throw Diagnostics::Error("Duplicate cooked scene object record.");
		}
	}

	void SerializeObjects(LevelArchive& archive, LevelDesc& level)
	{
		if (archive.IsLoading())
		{
			const std::string_view identity = archive.GetKey();
			const std::string_view fields = archive.ReadRecord();
			ReadObject(identity, fields, level);
			return;
		}

		for (const LevelObjectOverride& object : level.objects)
		{
			const Transform& transform = object.LocalTransform;
			const std::string identity = std::format("{:016X}:{}:{}:{:016X}", object.SourceInstance, object.SourceNode, object.SourceRecord, object.MeshAssetId);
			const std::string placement = std::format("{}|{}|{}", FormatFloat3(transform.GetTranslation()), FormatFloat3(transform.GetRotationEuler()), FormatFloat3(transform.GetScale()));
			archive.WriteField(identity, std::format("{}|{}|{:016X}", placement, object.bVisible, object.Material));
		}
	}
}
