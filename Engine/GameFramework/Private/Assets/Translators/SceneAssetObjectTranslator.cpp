#include "Assets/Translators/SceneAssetObjectTranslator.h"

#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Scene/Transform.h"

namespace Assets
{
	static SceneLightPayload BuildPayload(const CookedSceneLightRecord& light)
	{
		switch (light.kind)
		{
			case SceneLightKind::Directional:
				return SceneDirectionalLightDesc{.direction = light.direction, .illuminance = light.illuminance, .angularSizeRadians = light.angularSizeRadians};
			case SceneLightKind::Point:
				return PointLightDesc{
					.luminousIntensity = light.luminousIntensity,
					.range = light.range,
					.radius = light.radius,
					.distanceAttenuationCoefficients = light.distanceAttenuationCoefficients
				};
			case SceneLightKind::Spot:
				return SpotLightDesc{
					.direction = light.direction,
					.luminousIntensity = light.luminousIntensity,
					.range = light.range,
					.radius = light.radius,
					.distanceAttenuationCoefficients = light.distanceAttenuationCoefficients,
					.innerAngleRadians = light.innerAngleRadians,
					.outerAngleRadians = light.outerAngleRadians
				};
			case SceneLightKind::Rect:
				return RectLightDesc{.direction = light.direction, .luminance = light.luminance, .width = light.width, .tangent = light.tangent, .height = light.height};
			default:
				return {};
		}
	}

	SceneLightDesc BuildSceneAssetLight(const CookedSceneLightRecord& light)
	{
		const bool bVisible = (light.flags & kCookedSceneLightVisible) != 0u;
		return {.common = {.name = light.name, .worldTransform = light.worldTransform, .color = light.color, .bVisible = bVisible}, .payload = BuildPayload(light)};
	}

	SceneCameraEntry BuildSceneAssetCamera(const CookedSceneCameraRecord& cameraRecord)
	{
		const Transform cameraTransform(DirectX::XMLoadFloat4x4(&cameraRecord.worldTransform));
		const DirectX::XMFLOAT3 rotationEuler = cameraTransform.GetRotationEuler();

		return {
			.name = cameraRecord.name,
			.desc = {
				.position = cameraTransform.GetTranslation(),
				.yawRadians = rotationEuler.y,
				.pitchRadians = rotationEuler.x,
				.fovYDegrees = DirectX::XMConvertToDegrees(cameraRecord.fovYRadians),
				.nearZ = cameraRecord.nearZ,
				.farZ = cameraRecord.farZ
			}
		};
	}
}
