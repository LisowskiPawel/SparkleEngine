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
		const bool bTryParseHexUInt64 = Formatting::TryParseHexUInt64(text, id);
		if (!bTryParseHexUInt64)
		{
			const std::string message = std::format("Invalid scene object {} identity.", field);
			throw Diagnostics::Error(message);
		}

		return id;
	}

	static void ReadObject(std::string_view identity, std::string_view fields, LevelDesc& level)
	{
		constexpr std::size_t MaximumLevelObjects = 1u << 20u;
		const std::vector<std::string_view> key = Strings::Split(identity, ':');
		const std::vector<std::string_view> values = Strings::Split(fields, '|');
		const bool bInvalidObjectFields = key.size() != 4 || values.size() != 5;
		if (bInvalidObjectFields)
		{
			throw Diagnostics::Error("Scene object needs a source instance, node, record and mesh asset, followed by transform, visibility and material.");
		}

		const bool bObjectsSizeMatches = level.Objects.size() == MaximumLevelObjects;
		if (bObjectsSizeMatches)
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
		const bool bInvalidObjectReference = object.SourceInstance == 0 || object.MeshAssetId == Assets::InvalidAssetId;
		if (bInvalidObjectReference)
		{
			throw Diagnostics::Error("Scene object requires nonzero source instance and mesh identities.");
		}

		const auto& worldMatrix = object.LocalTransform.GetWorldMatrix();
		const DirectX::XMMATRIX inverse = DirectX::XMMatrixInverse(nullptr, worldMatrix);
		const bool bInvalidInverse = DirectX::XMMatrixIsNaN(inverse) || DirectX::XMMatrixIsInfinite(inverse);
		if (bInvalidInverse)
		{
			throw Diagnostics::Error("Scene object transform must have a finite inverse.");
		}

		level.Objects.push_back(object);
	}

	void ValidateObjects(LevelDesc& level)
	{
		const bool bImportsWholeScene = level.bImportSceneCameras && level.bImportSceneLights;
		const bool bRequiresScene = !bImportsWholeScene || !level.Objects.empty();
		const bool bMissingScene = bRequiresScene && level.SceneAsset.empty();
		if (bMissingScene)
		{
			throw Diagnostics::Error("Scene overrides require a cooked scene asset.");
		}

		std::ranges::sort(level.Objects, {}, &LevelObjectOverride::SourceRecord);
		const bool bFoundAdjacentFind = std::ranges::adjacent_find(level.Objects, {}, &LevelObjectOverride::SourceRecord) != level.Objects.end();
		if (bFoundAdjacentFind)
		{
			throw Diagnostics::Error("Duplicate cooked scene object record.");
		}
	}

	void SerializeObjects(LevelArchive& archive, LevelDesc& level)
	{
		const bool bIsLoading = static_cast<bool>(archive.IsLoading());
		if (bIsLoading)
		{
			const std::string_view identity = archive.GetKey();
			const std::string_view fields = archive.ReadRecord();
			ReadObject(identity, fields, level);
			return;
		}

		for (const LevelObjectOverride& object : level.Objects)
		{
			const Transform& transform = object.LocalTransform;
			const std::string identity = std::format("{:016X}:{}:{}:{:016X}", object.SourceInstance, object.SourceNode, object.SourceRecord, object.MeshAssetId);

			const auto translation = transform.GetTranslation();
			const auto rotationEuler = transform.GetRotationEuler();
			const auto scale = transform.GetScale();
			const std::string translationText = FormatFloat3(translation);
			const std::string rotationEulerText = FormatFloat3(rotationEuler);
			const std::string scaleText = FormatFloat3(scale);
			const std::string placement = std::format("{}|{}|{}", translationText, rotationEulerText, scaleText);

			const std::string serializedObject = std::format("{}|{}|{:016X}", placement, object.bVisible, object.Material);
			archive.WriteField(identity, serializedObject);
		}
	}
}
