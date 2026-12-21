#include "Scene/Inspection/SceneLightInspector.h"

#include "Scene/Transactions/EditorTransactionHistory.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace SceneLightInspector
{
	static DirectX::XMFLOAT2 DirectionToPitchYawDegrees(const DirectX::XMFLOAT3& direction) noexcept
	{
		const float clampedY = std::clamp(direction.y, -1.0f, 1.0f);
		const float pitch = std::asin(clampedY);
		const float yaw = std::atan2(direction.x, direction.z);
		return {DirectX::XMConvertToDegrees(pitch), DirectX::XMConvertToDegrees(yaw)};
	}

	static DirectX::XMFLOAT3 PitchYawDegreesToDirection(const DirectX::XMFLOAT2& pitchYawDegrees) noexcept
	{
		const float pitch = DirectX::XMConvertToRadians(pitchYawDegrees.x);
		const float yaw = DirectX::XMConvertToRadians(pitchYawDegrees.y);
		const float cosinePitch = std::cos(pitch);
		return {std::sin(yaw) * cosinePitch, std::sin(pitch), std::cos(yaw) * cosinePitch};
	}

	static bool EditDirection(const char* label, DirectX::XMFLOAT3& direction)
	{
		float values[] = {direction.x, direction.y, direction.z};

		if (!ImGui::DragFloat3(label, values, 0.01f, -1.0f, 1.0f, "%.3f"))
		{
			return false;
		}
		direction = {values[0], values[1], values[2]};
		return true;
	}

	static bool EditAngle(const char* label, float& radians, float maxDegrees, const char* format)
	{
		float degrees = DirectX::XMConvertToDegrees(radians);

		if (!ImGui::DragFloat(label, &degrees, 0.1f, 0.0f, maxDegrees, format))
		{
			return false;
		}
		radians = DirectX::XMConvertToRadians(degrees);
		return true;
	}

	static bool DrawCommon(SceneLightCommonDesc& light)
	{
		if (!ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen))
		{
			return false;
		}

		float color[] = {light.color.x, light.color.y, light.color.z};

		const bool bColorEdited = ImGui::ColorEdit3("Color", color, ImGuiColorEditFlags_Float);
		if (bColorEdited)
		{
			light.color = {color[0], color[1], color[2]};
		}
		return bColorEdited;
	}

	static bool DrawDirectionalRotation(SceneDirectionalLightDesc& light)
	{
		if (!ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
		{
			return false;
		}

		const auto pitchYaw = DirectionToPitchYawDegrees(light.direction);
		float values[] = {pitchYaw.x, pitchYaw.y};

		if (!ImGui::DragFloat2("Pitch / Yaw (deg)", values, 0.1f, -360.0f, 360.0f, "%.2f"))
		{
			return false;
		}
		light.direction = PitchYawDegreesToDirection({values[0], values[1]});
		return true;
	}

	static bool DrawDirectional(SceneDirectionalLightDesc& light, bool& bCastShadow)
	{
		bool bChanged = ImGui::DragFloat("Illuminance (lux)", &light.illuminance, 100.0f, 0.0f, 0.0f, "%.3f");
		bChanged |= EditDirection("Direction", light.direction);
		bChanged |= ImGui::Checkbox("Cast Shadow", &bCastShadow);
		bChanged |= EditAngle("Angular Size (deg)", light.angularSizeRadians, 30.0f, "%.3f");
		return bChanged;
	}

	static bool DrawLocalFalloff(PunctualLightFalloff& falloff)
	{
		bool bChanged = ImGui::DragFloat("Luminous Intensity (cd)", &falloff.luminousIntensity, 10.0f, 0.0f, 0.0f, "%.3f");
		bChanged |= ImGui::DragFloat("Range (m)", &falloff.range, 0.05f, 0.0f, 500.0f, "%.3f");
		bChanged |= ImGui::DragFloat("Radius (m)", &falloff.radius, 0.01f, 0.0f, 25.0f, "%.3f");
		return bChanged;
	}

	static bool DrawSpot(SpotLightDesc& light)
	{
		bool bChanged = DrawLocalFalloff(light.falloff);
		bChanged |= EditDirection("Direction", light.direction);
		bChanged |= EditAngle("Inner Angle (deg)", light.innerAngleRadians, 180.0f, "%.2f");
		bChanged |= EditAngle("Outer Angle (deg)", light.outerAngleRadians, 180.0f, "%.2f");
		return bChanged;
	}

	static bool DrawRect(RectLightDesc& light, bool& bCastShadow)
	{
		bool bChanged = ImGui::DragFloat("Luminance (cd/m^2)", &light.luminance, 10.0f, 0.0f, 0.0f, "%.3f");
		bChanged |= EditDirection("Direction", light.direction);
		bChanged |= EditDirection("Tangent", light.tangent);
		bChanged |= ImGui::DragFloat("Width (m)", &light.width, 0.05f, 0.0f, 100.0f, "%.3f");
		bChanged |= ImGui::DragFloat("Height (m)", &light.height, 0.05f, 0.0f, 100.0f, "%.3f");
		bChanged |= ImGui::Checkbox("Cast Shadow", &bCastShadow);
		return bChanged;
	}

	static bool DrawTypeProperties(SceneLightDesc& light, const char* kindLabel)
	{
		auto* directional = light.GetDirectional();
		const bool bRotationChanged = directional && DrawDirectionalRotation(*directional);
		const bool bKnownKind = light.GetKind() != SceneLightKind::Unknown;
		if (!bKnownKind || !ImGui::CollapsingHeader(kindLabel, ImGuiTreeNodeFlags_DefaultOpen))
		{
			return bRotationChanged;
		}
		if (directional)
		{
			const bool bPropertiesChanged = DrawDirectional(*directional, light.common.bCastShadow);
			return bRotationChanged || bPropertiesChanged;
		}
		if (auto* point = light.GetPoint())
		{
			return DrawLocalFalloff(point->falloff);
		}
		if (auto* spot = light.GetSpot())
		{
			return DrawSpot(*spot);
		}
		if (auto* rect = light.GetRect())
		{
			return DrawRect(*rect, light.common.bCastShadow);
		}
		return false;
	}

	void Build(const SceneLightDesc& current, EntityId entity, const char* kindLabel, EditorTransactionHistory& history)
	{
		SceneLightDesc draft = current;
		const bool bCommonEdited = DrawCommon(draft.common);
		const bool bTypeEdited = DrawTypeProperties(draft, kindLabel);
		if (bCommonEdited || bTypeEdited)
		{
			history.Execute(SetLightDescriptionCommand{entity, std::move(draft)}, SetLightDescriptionCommand{entity, current}, SceneEditInteraction::Continuous);
		}
	}
}
