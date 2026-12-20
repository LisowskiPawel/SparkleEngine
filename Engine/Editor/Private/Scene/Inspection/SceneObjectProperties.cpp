#include "Scene/Inspection/SceneObjectProperties.h"
#include "Assets/Public/Scene/Transform.h"
#include "Scene/Transactions/EditorTransactionHistory.h"
#include <imgui.h>

static bool EditTransformRow(const char* label, float (&values)[3], float speed, float minimum, float maximum, const char* format)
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
		bChanged |= ImGui::DragFloat("##Value", &values[axis], speed, minimum, maximum, format);
		ImGui::PopID();
	}
	ImGui::PopID();
	return bChanged;
}

static bool EditTranslation(Transform& transform) noexcept
{
	const auto position = transform.GetTranslation();
	float values[3] = {position.x, position.y, position.z};
	if (!EditTransformRow("Location", values, 0.05f, -500.0f, 500.0f, "%.3f"))
	{
		return false;
	}

	transform.SetTranslation({values[0], values[1], values[2]});
	return true;
}

static bool EditRotation(Transform& transform) noexcept
{
	const auto rotation = transform.GetRotationEuler();
	float values[3] = {DirectX::XMConvertToDegrees(rotation.x), DirectX::XMConvertToDegrees(rotation.y), DirectX::XMConvertToDegrees(rotation.z)};

	if (!EditTransformRow("Rotation", values, 0.1f, -360.0f, 360.0f, "%.2f"))
	{
		return false;
	}

	const DirectX::XMFLOAT3 editedRadians{DirectX::XMConvertToRadians(values[0]), DirectX::XMConvertToRadians(values[1]), DirectX::XMConvertToRadians(values[2])};
	transform.SetRotationEuler(editedRadians);
	return true;
}

static bool EditScale(Transform& transform) noexcept
{
	const auto scale = transform.GetScale();
	float values[3] = {scale.x, scale.y, scale.z};

	if (!EditTransformRow("Scale", values, 0.01f, 0.001f, 100.0f, "%.3f"))
	{
		return false;
	}

	transform.SetScale({values[0], values[1], values[2]});
	return true;
}

void SceneObjectProperties::DrawTransform(EntityId entity, const Transform& current, EditorTransactionHistory& history)
{
	if (!ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen) || !ImGui::BeginTable("##Transform", 4, ImGuiTableFlags_SizingStretchSame))
	{
		return;
	}

	ImGui::TableSetupColumn("Property");
	ImGui::TableSetupColumn("X");
	ImGui::TableSetupColumn("Y");
	ImGui::TableSetupColumn("Z");
	Transform transform = current;
	bool bChanged = EditTranslation(transform);
	bChanged |= EditRotation(transform);
	bChanged |= EditScale(transform);
	ImGui::EndTable();
	if (bChanged)
	{
		history.Execute(SetLocalTransformCommand{entity, transform}, SetLocalTransformCommand{entity, current}, SceneEditInteraction::Continuous);
	}
}
