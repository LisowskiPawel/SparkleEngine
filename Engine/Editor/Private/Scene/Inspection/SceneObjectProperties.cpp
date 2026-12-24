#include "Scene/Inspection/SceneObjectProperties.h"
#include "Assets/Public/Scene/Transform.h"
#include "Scene/Transactions/EditorTransactionHistory.h"
#include <imgui.h>

struct TransformRow final
{
	const char* Label;
	DirectX::XMFLOAT3 (Transform::*Read)() const noexcept;
	void (Transform::*Write)(const DirectX::XMFLOAT3&) noexcept;
	float Speed;
	float Minimum;
	float Maximum;
	const char* Format;
	bool bDisplayDegrees = false;
};

static bool EditTransformRow(Transform& transform, const TransformRow& row)
{
	const auto value = (transform.*row.Read)();
	const float displayScale = row.bDisplayDegrees ? DirectX::XMConvertToDegrees(1.0f) : 1.0f;
	float values[] = {value.x * displayScale, value.y * displayScale, value.z * displayScale};
	ImGui::PushID(row.Label);
	ImGui::TableNextRow();
	ImGui::TableSetColumnIndex(0);
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(row.Label);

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
		bChanged |= ImGui::DragFloat("##Value", &values[axis], row.Speed, row.Minimum, row.Maximum, row.Format);
		ImGui::PopID();
	}
	ImGui::PopID();
	if (bChanged)
	{
		const float storageScale = row.bDisplayDegrees ? DirectX::XMConvertToRadians(1.0f) : 1.0f;
		(transform.*row.Write)({values[0] * storageScale, values[1] * storageScale, values[2] * storageScale});
	}
	return bChanged;
}

void SceneObjectProperties::DrawTransform(EntityId entity, const Transform& current, EditorTransactionHistory& history)
{
	if (!ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen) || !ImGui::BeginTable("##Transform", 4, ImGuiTableFlags_SizingStretchSame))
	{
		return;
	}

	for (const char* column : {"Property", "X", "Y", "Z"})
	{
		ImGui::TableSetupColumn(column);
	}
	static const TransformRow rows[] = {
	    {"Location", &Transform::GetTranslation, &Transform::SetTranslation, 0.05f, -500.0f, 500.0f, "%.3f"},
	    {"Rotation", &Transform::GetRotationEuler, &Transform::SetRotationEuler, 0.1f, -360.0f, 360.0f, "%.2f", true},
	    {"Scale", &Transform::GetScale, &Transform::SetScale, 0.01f, 0.001f, 100.0f, "%.3f"},
	};
	Transform transform = current;
	bool bChanged = false;
	for (const TransformRow& row : rows)
	{
		bChanged |= EditTransformRow(transform, row);
	}
	ImGui::EndTable();
	if (bChanged)
	{
		history.Execute(SetLocalTransformCommand{entity, transform}, SetLocalTransformCommand{entity, current}, SceneEditInteraction::Continuous);
	}
}
