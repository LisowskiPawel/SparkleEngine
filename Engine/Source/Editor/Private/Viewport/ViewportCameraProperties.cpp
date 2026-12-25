// Lets the user adjust how the editor viewport's camera projects, moves and exposes the scene.

#include "Viewport/ViewportCameraProperties.h"
#include "Icons/EditorGlyphs.h"

#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Settings/ConsoleVariableWidgets.h"
#include "Settings/Rendering/ExposureSettingsEditor.h"
#include "Viewport/EditorViewportSettings.h"

#include <imgui.h>

static void DrawCameraProperties(EditorViewportSettingsState& settings)
{
	static constexpr ComboOption projections[] = {
		{"Perspective", static_cast<int>(CameraProjectionKind::Perspective)},
		{"Orthographic", static_cast<int>(CameraProjectionKind::Orthographic)},
	};

	ImGui::SeparatorText("Projection");
	int projection = static_cast<int>(settings.ProjectionKind);
	if (SelectOption("Mode", projection, projections))
	{
		settings.ProjectionKind = static_cast<CameraProjectionKind>(projection);
	}
	if (settings.ProjectionKind == CameraProjectionKind::Orthographic)
	{
		ImGui::DragFloat("Ortho height (m)", &settings.OrthographicHeightMeters, 0.1f, 0.001f, 1000000.0f, "%.3f", ImGuiSliderFlags_Logarithmic);
	}

	ImGui::SeparatorText("Navigation");
	CameraNavigationSettings& navigation = settings.Navigation;
	const float minimumSpeed = navigation.MinimumMoveSpeedMetersPerSecond;
	const float maximumSpeed = navigation.MaximumMoveSpeedMetersPerSecond;
	constexpr ImGuiSliderFlags flags = ImGuiSliderFlags_Logarithmic;
	ImGui::DragFloat("Move speed (m/s)", &navigation.MoveSpeedMetersPerSecond, 0.01f, minimumSpeed, maximumSpeed, "%.4f", flags);
	ImGui::DragFloat("Rotation speed (deg/px)", &navigation.RotationSpeedDegreesPerPixel, 0.005f, 0.001f, 10.0f, "%.4f", flags);
	ImGui::Checkbox("Invert Y", &navigation.bInvertY);
}

void DrawViewportCameraProperties(EditorViewportSettings& settings, RenderViewportExtent extent, bool bDisableInteraction)
{
	constexpr const char* popupId = "##ViewportCameraProperties";
	ImGui::BeginDisabled(bDisableInteraction);
	if (ImGui::Button(EditorGlyphs::Camera))
	{
		ImGui::OpenPopup(popupId);
	}
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("Viewport camera and exposure");

	const float dpiScale = ImGui::GetStyle().FontScaleDpi;
	ImGui::SetNextWindowSizeConstraints(ImVec2(430.0f * dpiScale, 0.0f), ImVec2(560.0f * dpiScale, 720.0f * dpiScale));
	if (ImGui::BeginPopup(popupId))
	{
		if (bDisableInteraction)
		{
			ImGui::CloseCurrentPopup();
		}
		else
		{
			EditorViewportSettingsState draft = settings.GetState();
			if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen))
			{
				DrawCameraProperties(draft);
				if (extent.IsValid())
				{
					const float aspectRatio = static_cast<float>(extent.Width) / static_cast<float>(extent.Height);
					ImGui::TextDisabled("Aspect ratio: %.3f", aspectRatio);
				}
			}
			if (ImGui::CollapsingHeader("Exposure Overrides"))
			{
				ExposureSettingsEditor::DrawOverrides(draft.Exposure);
			}
			settings.Apply(draft);
		}
		ImGui::EndPopup();
	}
}
