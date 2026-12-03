#include "PCH.h"
#include "Level/Parsing/LevelObjectFields.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Level/Parsing/LevelParserCommon.h"

#include <algorithm>
#include <charconv>
#include <ostream>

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

	LevelObjectOverride ParseLevelObject(std::string_view identity, std::string_view fields)
	{
		const auto key = Strings::Split(identity, ':');
		const auto values = Strings::Split(fields, '|');
		if (key.size() != 4 || values.size() != 5)
		{
			throw Diagnostics::Error("Scene object needs a source instance, node, record and mesh asset, followed by transform, visibility and material.");
		}
		LevelObjectOverride object;
		if (key[0].size() != 16 || !Formatting::TryParseHexUInt64(key[0], object.SourceInstance) || object.SourceInstance == 0 || values[4].size() != 16
		    || !Formatting::TryParseHexUInt64(values[4], object.Material))
		{
			throw Diagnostics::Error("Invalid scene object source instance or material identity.");
		}
		object.SourceNode = ParseSourceRecord(key[1]);
		object.SourceRecord = ParseSourceRecord(key[2]);
		const bool bMeshIdParsed = key[3].size() == 16 && Formatting::TryParseHexUInt64(key[3], object.MeshAssetId);
		if (!bMeshIdParsed || object.MeshAssetId == Assets::InvalidCookedAssetId)
		{
			throw Diagnostics::Error("Invalid scene object mesh asset identity.");
		}
		const auto translation = ParseFloat3(values[0], "object translation");
		const auto rotation = ParseFloat3(values[1], "object rotation");
		const auto scale = ParseFloat3(values[2], "object scale");
		object.LocalTransform = Transform(translation, rotation, scale);
		const auto inverse = DirectX::XMMatrixInverse(nullptr, object.LocalTransform.GetWorldMatrix());
		if (DirectX::XMMatrixIsNaN(inverse) || DirectX::XMMatrixIsInfinite(inverse))
		{
			throw Diagnostics::Error("Scene object transform must have a finite inverse.");
		}
		object.bVisible = ParseBool(values[3], "object visibility");
		return object;
	}

	void ValidateLevelObjects(LevelDesc& description)
	{
		if (description.sceneAsset.empty() && (description.sceneCamera || !description.bImportSceneLights || !description.objects.empty()))
		{
			throw Diagnostics::Error("Scene overrides require a cooked scene asset.");
		}
		std::ranges::sort(description.objects, {}, &LevelObjectOverride::SourceRecord);
		if (std::ranges::adjacent_find(description.objects, {}, &LevelObjectOverride::SourceRecord) != description.objects.end())
		{
			throw Diagnostics::Error("Duplicate cooked scene object record.");
		}
	}

	static void WriteFloat3(std::ostream& output, const DirectX::XMFLOAT3& value)
	{
		output << value.x << ',' << value.y << ',' << value.z;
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
			output << Formatting::FormatHexUInt64(object.SourceInstance) << ':' << object.SourceNode << ':' << object.SourceRecord << ':'
			       << Formatting::FormatHexUInt64(object.MeshAssetId) << " = ";
			WriteFloat3(output, object.LocalTransform.GetTranslation());
			output << '|';
			WriteFloat3(output, object.LocalTransform.GetRotationEuler());
			output << '|';
			WriteFloat3(output, object.LocalTransform.GetScale());
			output << '|' << (object.bVisible ? "true" : "false") << '|' << Formatting::FormatHexUInt64(object.Material) << '\n';
		}
		output << '\n';
	}
}
