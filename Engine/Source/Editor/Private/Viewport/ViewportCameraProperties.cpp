// Lets the user adjust how the editor viewport's camera projects, moves and exposes the scene.

#include "Viewport/ViewportPanel.h"

#include "Icons/EditorGlyphs.h"
#include "Settings/ConsoleVariableWidgets.h"
#include "Settings/Rendering/ExposureSettingsEditor.h"

#include <imgui.h>

static void EditProjectionAndNavigation(EditorViewportSettingsState& settings)
{
	static constexpr ComboOption projections[] = {
		{"Perspective", static_cast<int>(CameraProjectionKind::Perspective)},
		{"Orthographic", static_cast<int>(CameraProjectionKind::Orthographic)},
	};

	ImGui::SeparatorText("Projection");
	int projection = static_cast<int>(settings.ProjectionKind);
	const bool bSelectOption = SelectOption("Mode", projection, projections);
	if (bSelectOption)
	{
		settings.ProjectionKind = static_cast<CameraProjectionKind>(projection);
	}

	const bool bIsOrthographic = settings.ProjectionKind == CameraProjectionKind::Orthographic;
	if (bIsOrthographic)
	{
		ImGui::DragFloat("Ortho height (m)", &settings.OrthographicHeightMeters, 0.1f);
	}

	ImGui::SeparatorText("Navigation");
	CameraNavigationSettings& navigation = settings.Navigation;
	ImGui::DragFloat("Move speed (m/s)", &navigation.MoveSpeedMetersPerSecond, 0.01f, 0.0f, 0.0f, "%.4f");
	ImGui::DragFloat("Rotation speed (deg/px)", &navigation.RotationSpeedDegreesPerPixel, 0.005f, 0.0f, 0.0f, "%.4f");
	ImGui::Checkbox("Invert Y", &navigation.bInvertY);
}

void ViewportPanel::DrawCameraProperties()
{
	constexpr const char* popupId = "##ViewportCameraProperties";
	const bool bButtonPressed = ImGui::Button(EditorGlyphs::Camera);
	if (bButtonPressed)
	{
		ImGui::OpenPopup(popupId);
	}

	ImGui::SetItemTooltip("Viewport camera and exposure");

	const float dpiScale = ImGui::GetStyle().FontScaleDpi;
	ImGui::SetNextWindowSizeConstraints(ImVec2(430.0f * dpiScale, 0.0f), ImVec2(560.0f * dpiScale, 720.0f * dpiScale));
	const bool bPopupOpen = ImGui::BeginPopup(popupId);
	if (!bPopupOpen)
	{
		return;
	}

	EditorViewportSettingsState draft = m_settings.GetState();
	const bool bExpanded = ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen);
	if (bExpanded)
	{
		EditProjectionAndNavigation(draft);
		const RenderViewportExtent extent = m_renderRequest.Extent;
		const bool bExtentValid = extent.IsValid();
		if (bExtentValid)
		{
			const float aspectRatio = static_cast<float>(extent.Width) / static_cast<float>(extent.Height);
			ImGui::TextDisabled("Aspect ratio: %.3f", aspectRatio);
		}
	}

	const bool bIsExpanded = ImGui::CollapsingHeader("Exposure Overrides");
	if (bIsExpanded)
	{
		ExposureSettingsEditor::DrawOverrides(draft.Exposure);
	}

	m_settings.Apply(draft);
	ImGui::EndPopup();
}
