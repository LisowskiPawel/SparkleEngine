#include "PCH.h"
#include "Scene/Inspection/SceneMeshInspector.h"

#include "Scene/Inspection/SceneObjectProperties.h"
#include "Scene/Transactions/EditorTransactionHistory.h"
#include "Widgets/UiDetailsWidgets.h"
#include "World/WorldReadView.h"

#include <cstdio>

namespace SceneMeshInspector
{
	static void BuildMeshCategory(const WorldMeshReadData& mesh) noexcept;
	static void BuildMaterialsCategory(const WorldMeshReadData& mesh) noexcept;

	void Build(const WorldMeshReadData& mesh, EditorTransactionHistory& transactionHistory) noexcept
	{
		SceneObjectProperties::DrawTransform(mesh.Entity, mesh.LocalTransform, {0.0f, 0.0f, 0.0f}, transactionHistory);
		BuildMeshCategory(mesh);
		SceneObjectProperties::DrawVisibility(mesh.Entity, mesh.bVisible, transactionHistory);
		BuildMaterialsCategory(mesh);
	}

	static void BuildMeshCategory(const WorldMeshReadData& mesh) noexcept
	{
		const bool bMeshOpen = EditorWidgets::DrawDetailsCategory("Mesh");

		if (!bMeshOpen)
		{
			return;
		}

		char value[64] = {};
		std::snprintf(value, sizeof(value), "%llu", static_cast<unsigned long long>(mesh.MeshAssetId));
		EditorWidgets::DrawDetailsValueRow("Asset Id", value);
	}

	static void BuildMaterialsCategory(const WorldMeshReadData& mesh) noexcept
	{
		const bool bMaterialsOpen = EditorWidgets::DrawDetailsCategory("Materials");

		if (!bMaterialsOpen)
		{
			return;
		}
		char buffer[64] = "None";
		if (mesh.Material.IsValid())
		{
			std::snprintf(buffer, sizeof(buffer), "Material %u", mesh.Material.GetIndex());
		}
		EditorWidgets::DrawDetailsValueRow("Element 0", buffer);
	}
}
