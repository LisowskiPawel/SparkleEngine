#include "Assets/Public/Cooked/CookedSceneManifest.h"

#include "CookedSceneLightBuilder.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Types/ImportedLight.h"

#include <cstring>
#include <format>

namespace CookedSceneLightBuilder
{
	static SceneLightKind ToCookedLightKind(ImportedLightKind lightKind) noexcept
	{
		switch (lightKind)
		{
			case ImportedLightKind::Directional:
				return SceneLightKind::Directional;
			case ImportedLightKind::Point:
				return SceneLightKind::Point;
			case ImportedLightKind::Spot:
				return SceneLightKind::Spot;
			case ImportedLightKind::Rect:
				return SceneLightKind::Rect;
			case ImportedLightKind::Unknown:
			default:
				return SceneLightKind::Unknown;
		}
	}

	void BuildLights(std::span<const ImportedLight> lights, std::vector<Assets::CookedSceneLightRecord>& records)
	{
		records.reserve(lights.size());

		for (std::size_t lightIndex = 0; lightIndex < lights.size(); ++lightIndex)
		{
			const ImportedLight& importedLight = lights[lightIndex];
			const SceneLightKind kind = ToCookedLightKind(importedLight.kind);

			const bool bInvalidLightDescription = importedLight.name.size() >= Assets::kCookedSceneLightNameCapacity || kind == SceneLightKind::Unknown;

			if (bInvalidLightDescription)
			{
				throw Diagnostics::Error(std::format("Imported light {} exceeds the cooked light contract.", lightIndex));
			}
			Assets::CookedSceneLightRecord lightRecord;
			if (!importedLight.name.empty())
			{
				std::memcpy(lightRecord.name, importedLight.name.data(), importedLight.name.size());
			}

			lightRecord.kind = kind;
			lightRecord.worldTransform = importedLight.worldTransform;
			lightRecord.direction = importedLight.direction;
			lightRecord.color = importedLight.color;
			lightRecord.illuminance = importedLight.illuminance;
			lightRecord.luminousIntensity = importedLight.luminousIntensity;
			lightRecord.luminance = importedLight.luminance;
			lightRecord.range = importedLight.range;
			lightRecord.distanceAttenuationCoefficients = importedLight.distanceAttenuationCoefficients;
			lightRecord.radius = importedLight.radius;
			lightRecord.innerAngleRadians = importedLight.innerAngleRadians;
			lightRecord.outerAngleRadians = importedLight.outerAngleRadians;
			lightRecord.angularSizeRadians = importedLight.angularSizeRadians;
			lightRecord.tangent = importedLight.tangent;
			lightRecord.width = importedLight.width;
			lightRecord.height = importedLight.height;
			lightRecord.sourceNodeIndex = importedLight.sourceNodeIndex;
			lightRecord.flags = importedLight.bVisible ? 1u : 0u;
			records.push_back(lightRecord);
		}
	}
}
