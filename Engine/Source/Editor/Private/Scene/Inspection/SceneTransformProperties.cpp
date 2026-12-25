// The inspector's controls for where an object sits in the world: its location, rotation and scale.

#include "Scene/Inspection/SceneTransformProperties.h"

#include "Assets/Public/Scene/Transform.h"
#include "Scene/Transactions/EditorTransactionHistory.h"

#include <imgui.h>

static bool EditVectorRow(const char* label, DirectX::XMFLOAT3& value, float speed, float minimum, float maximum, const char* format)
{
	ImGui::PushID(label);
	ImGui::TableNextRow();
	ImGui::TableSetColumnIndex(0);
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(label);

	constexpr const char* axes[] = {"X", "Y", "Z"};
	constexpr ImVec4 colors[] = {{0.88f, 0.39f, 0.39f, 1.0f}, {0.52f, 0.76f, 0.42f, 1.0f}, {0.40f, 0.61f, 0.90f, 1.0f}};
	bool bChanged = false;
	for (int axis = 0; axis < 3; ++axis)
	{
		ImGui::TableSetColumnIndex(axis + 1);
		ImGui::AlignTextToFramePadding();
		ImGui::TextColored(colors[axis], "%s", axes[axis]);
		ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
		ImGui::SetNextItemWidth(-1.0f);
		ImGui::PushID(axis);
		bChanged |= ImGui::DragFloat("##Value", &value.x + axis, speed, minimum, maximum, format);
		ImGui::PopID();
	}
	ImGui::PopID();
	return bChanged;
}

static DirectX::XMFLOAT3 Scale(const DirectX::XMFLOAT3& value, float factor) noexcept
{
	return {value.x * factor, value.y * factor, value.z * factor};
}

void DrawTransformProperties(EntityId entity, const Transform& current, EditorTransactionHistory& history)
{
	if (!ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen) || !ImGui::BeginTable("##Transform", 4, ImGuiTableFlags_SizingStretchSame))
	{
		return;
	}

	DirectX::XMFLOAT3 location = current.GetTranslation();
	DirectX::XMFLOAT3 rotationDegrees = Scale(current.GetRotationEuler(), DirectX::XMConvertToDegrees(1.0f));
	DirectX::XMFLOAT3 scale = current.GetScale();
	const bool bMoved = EditVectorRow("Location", location, 0.05f, -500.0f, 500.0f, "%.3f");
	const bool bRotated = EditVectorRow("Rotation", rotationDegrees, 0.1f, -360.0f, 360.0f, "%.2f");
	const bool bScaled = EditVectorRow("Scale", scale, 0.01f, 0.001f, 100.0f, "%.3f");
	ImGui::EndTable();

	const bool bPlacementChanged = bMoved || bRotated;
	if (bPlacementChanged || bScaled)
	{
		const DirectX::XMFLOAT3 rotation = bRotated ? Scale(rotationDegrees, DirectX::XMConvertToRadians(1.0f)) : current.GetRotationEuler();
		history.Execute(SetLocalTransformCommand{entity, Transform(location, rotation, scale)}, SetLocalTransformCommand{entity, current}, SceneEditInteraction::Continuous);
	}
}
