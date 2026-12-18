#include "PCH.h"
#include "Scene/Inspection/SceneCameraInspector.h"

#include "Scene/Inspection/SceneObjectProperties.h"
#include "Scene/Transactions/EditorTransactionHistory.h"
#include "Widgets/UiDetailsWidgets.h"
#include "World/WorldReadView.h"

#include <cstdio>

namespace SceneCameraInspector
{
	static void BuildCameraCategory(const WorldCameraReadData& camera, EditorTransactionHistory& transactionHistory) noexcept;

	void Build(const WorldCameraReadData& camera, EditorTransactionHistory& transactionHistory) noexcept
	{
		SceneObjectProperties::DrawTransform(camera.Entity, camera.LocalTransform, {0.0f, 0.0f, -4.0f}, transactionHistory);
		BuildCameraCategory(camera, transactionHistory);
		SceneObjectProperties::DrawVisibility(camera.Entity, camera.bVisible, transactionHistory);
	}

	static void BuildCameraCategory(const WorldCameraReadData& camera, EditorTransactionHistory& transactionHistory) noexcept
	{
		const bool bCameraOpen = EditorWidgets::DrawDetailsCategory("Camera");

		if (!bCameraOpen)
		{
			return;
		}

		CameraDesc after = camera.Description;
		bool bChanged = false;
		const float defaultFov = 60.0f, defaultNear = 0.1f, defaultFar = 1000.0f;

		bChanged |= EditorWidgets::EditDetailsFloat("Field Of View", after.fovYDegrees, 0.1f, 1.0f, 179.0f, "%.1f", &defaultFov);
		bChanged |= EditorWidgets::EditDetailsFloat("Near Clip", after.nearZ, 0.01f, 0.001f, after.farZ, "%.3f", &defaultNear);
		bChanged |= EditorWidgets::EditDetailsFloat("Far Clip", after.farZ, 1.0f, after.nearZ, 100000.0f, "%.3f", &defaultFar);

		char buffer[64] = {};
		std::snprintf(buffer, sizeof(buffer), "%.3f", camera.AspectRatio);
		EditorWidgets::DrawDetailsValueRow("Aspect Ratio", buffer);

		if (bChanged)
		{
			transactionHistory.Execute(SetCameraDescriptionCommand{camera.Entity, after}, SetCameraDescriptionCommand{camera.Entity, camera.Description}, SceneEditInteraction::Continuous);
		}
	}
}
