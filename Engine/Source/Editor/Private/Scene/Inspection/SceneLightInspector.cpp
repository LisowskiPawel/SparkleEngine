// The inspector's controls for a light, in the photometric units each light kind is authored in.

#include "Scene/Inspection/SceneLightInspector.h"

#include "Scene/Transactions/EditorTransactionHistory.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <utility>

static bool EditDirection(const char* label, DirectX::XMFLOAT3& direction)
{
	return ImGui::DragFloat3(label, &direction.x, 0.01f, -1.0f, 1.0f, "%.3f");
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

static bool EditRotation(DirectX::XMFLOAT3& direction)
{
	const float currentPitch = std::asin(std::clamp(direction.y, -1.0f, 1.0f));
	const float currentYaw = std::atan2(direction.x, direction.z);
	float degrees[] = {DirectX::XMConvertToDegrees(currentPitch), DirectX::XMConvertToDegrees(currentYaw)};
	if (!ImGui::DragFloat2("Pitch / Yaw (deg)", degrees, 0.1f, -360.0f, 360.0f, "%.2f"))
	{
		return false;
	}
	const float pitch = DirectX::XMConvertToRadians(degrees[0]);
	const float yaw = DirectX::XMConvertToRadians(degrees[1]);
	direction = {std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
	return true;
}

static bool EditEmission(float& luminousIntensity, float& attenuationRange, float& sourceRadius)
{
	bool bChanged = ImGui::DragFloat("Luminous Intensity (cd)", &luminousIntensity, 10.0f, 0.0f, 0.0f, "%.3f");
	bChanged |= ImGui::DragFloat("Range (m)", &attenuationRange, 0.05f, 0.0f, 500.0f, "%.3f");
	bChanged |= ImGui::DragFloat("Radius (m)", &sourceRadius, 0.01f, 0.0f, 25.0f, "%.3f");
	return bChanged;
}

static bool EditDirectional(SceneDirectionalLightDesc& light, bool& bCastShadow)
{
	bool bChanged = ImGui::DragFloat("Illuminance (lux)", &light.illuminance, 100.0f, 0.0f, 0.0f, "%.3f");
	bChanged |= EditDirection("Direction", light.direction);
	bChanged |= ImGui::Checkbox("Cast Shadow", &bCastShadow);
	bChanged |= EditAngle("Angular Size (deg)", light.angularSizeRadians, 30.0f, "%.3f");
	return bChanged;
}

static bool EditSpot(SpotLightDesc& light)
{
	bool bChanged = EditEmission(light.luminousIntensity, light.attenuationRange, light.sourceRadius);
	bChanged |= EditDirection("Direction", light.direction);
	bChanged |= EditAngle("Inner Angle (deg)", light.innerAngleRadians, 180.0f, "%.2f");
	bChanged |= EditAngle("Outer Angle (deg)", light.outerAngleRadians, 180.0f, "%.2f");
	return bChanged;
}

static bool EditRect(RectLightDesc& light, bool& bCastShadow)
{
	bool bChanged = ImGui::DragFloat("Luminance (cd/m^2)", &light.luminance, 10.0f, 0.0f, 0.0f, "%.3f");
	bChanged |= EditDirection("Direction", light.direction);
	bChanged |= EditDirection("Tangent", light.tangent);
	bChanged |= ImGui::DragFloat("Width (m)", &light.width, 0.05f, 0.0f, 100.0f, "%.3f");
	bChanged |= ImGui::DragFloat("Height (m)", &light.height, 0.05f, 0.0f, 100.0f, "%.3f");
	bChanged |= ImGui::Checkbox("Cast Shadow", &bCastShadow);
	return bChanged;
}

static bool EditPayload(SceneLightDesc& light)
{
	if (SceneDirectionalLightDesc* directional = light.GetDirectional())
	{
		return EditDirectional(*directional, light.common.bCastShadow);
	}
	if (PointLightDesc* point = light.GetPoint())
	{
		return EditEmission(point->luminousIntensity, point->attenuationRange, point->sourceRadius);
	}
	if (SpotLightDesc* spot = light.GetSpot())
	{
		return EditSpot(*spot);
	}
	return EditRect(*light.GetRect(), light.common.bCastShadow);
}

void DrawLightProperties(const SceneLightDesc& current, EntityId entity, const char* kindLabel, EditorTransactionHistory& history)
{
	SceneLightDesc draft = current;
	bool bChanged = false;
	if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen))
	{
		bChanged = ImGui::ColorEdit3("Color", &draft.common.color.x, ImGuiColorEditFlags_Float);
	}
	SceneDirectionalLightDesc* directional = draft.GetDirectional();
	if (directional && ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
	{
		bChanged |= EditRotation(directional->direction);
	}
	if (current.GetKind() != SceneLightKind::Unknown && ImGui::CollapsingHeader(kindLabel, ImGuiTreeNodeFlags_DefaultOpen))
	{
		bChanged |= EditPayload(draft);
	}
	if (bChanged)
	{
		history.Execute(SetLightDescriptionCommand{entity, std::move(draft)}, SetLightDescriptionCommand{entity, current}, SceneEditInteraction::Continuous);
	}
}
