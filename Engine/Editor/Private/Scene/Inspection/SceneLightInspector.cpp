#include "Scene/Inspection/SceneLightInspector.h"

#include "Scene/Transactions/EditorTransactionHistory.h"
#include "Assets/Public/Scene/Lighting/PointLightDesc.h"
#include "Assets/Public/Scene/Lighting/RectLightDesc.h"
#include "Assets/Public/Scene/Lighting/SceneDirectionalLightDesc.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "Assets/Public/Scene/Lighting/SpotLightDesc.h"
#include "Widgets/UiDetailsWidgets.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace SceneLightInspector
{
	using namespace EditorWidgets;

	static DirectX::XMFLOAT3 DirectionToRotationDegrees(const DirectX::XMFLOAT3& direction) noexcept
	{
		const float upperClampedY = (std::min) (1.0f, direction.y);
		const float clampedY = (std::max) (-1.0f, upperClampedY);
		const float pitch = std::asin(clampedY);
		const float yaw = std::atan2(direction.x, direction.z);
		return {DirectX::XMConvertToDegrees(pitch), DirectX::XMConvertToDegrees(yaw), 0.0f};
	}

	static DirectX::XMFLOAT3 RotationDegreesToDirection(const DirectX::XMFLOAT3& rotationDegrees) noexcept
	{
		const float pitch = DirectX::XMConvertToRadians(rotationDegrees.x);
		const float yaw = DirectX::XMConvertToRadians(rotationDegrees.y);
		const float cosinePitch = std::cos(pitch);
		return {std::sin(yaw) * cosinePitch, std::sin(pitch), std::cos(yaw) * cosinePitch};
	}

	static bool EditDirection(const char* label, DirectX::XMFLOAT3& direction, const DirectX::XMFLOAT3& reset)
	{
		float values[] = {direction.x, direction.y, direction.z};
		const float defaults[] = {reset.x, reset.y, reset.z};
		if (!EditDetailsFloat3(label, values, 0.01f, -1.0f, 1.0f, "%.3f", defaults))
		{
			return false;
		}
		direction = {values[0], values[1], values[2]};
		return true;
	}

	static bool EditAngle(const char* label, float& radians, float maxDegrees, float defaultRadians, const char* format)
	{
		float degrees = DirectX::XMConvertToDegrees(radians);
		const float defaultDegrees = DirectX::XMConvertToDegrees(defaultRadians);
		if (!EditDetailsFloat(label, degrees, 0.1f, 0.0f, maxDegrees, format, &defaultDegrees))
		{
			return false;
		}
		radians = DirectX::XMConvertToRadians(degrees);
		return true;
	}

	static bool DrawCommon(SceneLightCommonDesc& light)
	{
		if (!DrawDetailsCategory("Light"))
		{
			return false;
		}

		const SceneLightCommonDesc defaults;
		float color[] = {light.color.x, light.color.y, light.color.z};
		const float defaultColor[] = {defaults.color.x, defaults.color.y, defaults.color.z};
		const bool bColorEdited = EditDetailsColor3("Color", color, defaultColor);
		if (bColorEdited)
		{
			light.color = {color[0], color[1], color[2]};
		}
		const bool bVisibilityEdited = EditDetailsCheckbox("Visible", light.bVisible, &defaults.bVisible);
		return bColorEdited || bVisibilityEdited;
	}

	static bool DrawDirectionalRotation(SceneDirectionalLightDesc& light)
	{
		if (!DrawDetailsCategory("Transform"))
		{
			return false;
		}

		const auto rotation = DirectionToRotationDegrees(light.direction);
		const auto reset = DirectionToRotationDegrees(SceneDirectionalLightDesc{}.direction);
		float values[] = {rotation.x, rotation.y, rotation.z};
		const float defaults[] = {reset.x, reset.y, reset.z};
		if (!EditDetailsFloat3("Rotation (deg)", values, 0.1f, -360.0f, 360.0f, "%.2f", defaults))
		{
			return false;
		}
		light.direction = RotationDegreesToDirection({values[0], values[1], values[2]});
		return true;
	}

	static bool DrawDirectional(SceneDirectionalLightDesc& light)
	{
		bool bChanged = DrawDirectionalRotation(light);
		if (DrawDetailsCategory("Directional Light"))
		{
			const SceneDirectionalLightDesc defaults;
			bChanged |= EditDetailsFloat("Illuminance (lux)", light.illuminance, 100.0f, 0.0f, 0.0f, "%.3f", &defaults.illuminance);
			bChanged |= EditDirection("Direction", light.direction, defaults.direction);
			bChanged |= EditDetailsCheckbox("Cast Shadow", light.bCastShadow, &defaults.bCastShadow);
			bChanged |= EditAngle("Angular Size (deg)", light.angularSizeRadians, 30.0f, defaults.angularSizeRadians, "%.3f");
		}
		return bChanged;
	}

	static bool DrawLocalFalloff(float& intensity, float& range, float& radius)
	{
		const PointLightDesc defaults;
		bool bChanged = EditDetailsFloat("Luminous Intensity (cd)", intensity, 10.0f, 0.0f, 0.0f, "%.3f", &defaults.luminousIntensity);
		bChanged |= EditDetailsFloat("Range (m)", range, 0.05f, 0.0f, 500.0f, "%.3f", &defaults.range);
		bChanged |= EditDetailsFloat("Radius (m)", radius, 0.01f, 0.0f, 25.0f, "%.3f", &defaults.radius);
		return bChanged;
	}

	static bool DrawSpot(SpotLightDesc& light)
	{
		if (!DrawDetailsCategory("Spot Light"))
		{
			return false;
		}

		const SpotLightDesc defaults;
		bool bChanged = DrawLocalFalloff(light.luminousIntensity, light.range, light.radius);
		bChanged |= EditDirection("Direction", light.direction, defaults.direction);
		bChanged |= EditAngle("Inner Angle (deg)", light.innerAngleRadians, 180.0f, defaults.innerAngleRadians, "%.2f");
		bChanged |= EditAngle("Outer Angle (deg)", light.outerAngleRadians, 180.0f, defaults.outerAngleRadians, "%.2f");
		return bChanged;
	}

	static bool DrawRect(RectLightDesc& light)
	{
		if (!DrawDetailsCategory("Rect Light"))
		{
			return false;
		}

		const RectLightDesc defaults;
		bool bChanged = EditDetailsFloat("Luminance (cd/m^2)", light.luminance, 10.0f, 0.0f, 0.0f, "%.3f", &defaults.luminance);
		bChanged |= EditDirection("Direction", light.direction, defaults.direction);
		bChanged |= EditDirection("Tangent", light.tangent, defaults.tangent);
		bChanged |= EditDetailsFloat("Width (m)", light.width, 0.05f, 0.0f, 100.0f, "%.3f", &defaults.width);
		bChanged |= EditDetailsFloat("Height (m)", light.height, 0.05f, 0.0f, 100.0f, "%.3f", &defaults.height);
		bChanged |= EditDetailsCheckbox("Cast Shadow", light.bCastShadow, &defaults.bCastShadow);
		return bChanged;
	}

	static bool DrawTypeProperties(SceneLightDesc& light)
	{
		if (auto* directional = light.GetDirectional())
		{
			return DrawDirectional(*directional);
		}
		if (auto* point = light.GetPoint())
		{
			return DrawDetailsCategory("Point Light") && DrawLocalFalloff(point->luminousIntensity, point->range, point->radius);
		}
		if (auto* spot = light.GetSpot())
		{
			return DrawSpot(*spot);
		}
		if (auto* rect = light.GetRect())
		{
			return DrawRect(*rect);
		}
		return false;
	}

	void Build(const SceneLightDesc& current, EntityId entity, EditorTransactionHistory& history)
	{
		SceneLightDesc draft = current;
		const bool bCommonEdited = DrawCommon(draft.common);
		const bool bTypeEdited = DrawTypeProperties(draft);
		if (bCommonEdited || bTypeEdited)
		{
			history.Execute(SetLightDescriptionCommand{entity, std::move(draft)}, SetLightDescriptionCommand{entity, current}, SceneEditInteraction::Continuous);
		}
	}
}
