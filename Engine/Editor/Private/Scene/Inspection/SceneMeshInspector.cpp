#include "Scene/Inspection/SceneMeshInspector.h"
#include "Scene/Inspection/SceneObjectProperties.h"
#include "World/WorldReadView.h"

#include <imgui.h>

void SceneMeshInspector::Build(const WorldMeshReadData& mesh, EditorTransactionHistory& history)
{
	SceneObjectProperties::DrawTransform(mesh.Entity, mesh.LocalTransform, {0.0f, 0.0f, 0.0f}, history);
	SceneObjectProperties::DrawVisibility(mesh.Entity, mesh.bVisible, history);
	if (ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Text("Asset ID: %llu", static_cast<unsigned long long>(mesh.MeshAssetId));
		if (mesh.Material.IsValid())
		{
			ImGui::Text("Material: %u", mesh.Material.GetIndex());
		}
	}
}
