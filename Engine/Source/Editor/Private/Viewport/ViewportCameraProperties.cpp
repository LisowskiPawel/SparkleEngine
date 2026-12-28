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

	constexpr ImGuiSliderFlags flags = ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp;
	ImGui::SeparatorText("Projection");
	int projection = static_cast<int>(settings.ProjectionKind);
	if (SelectOption("Mode", projection, projections))
	{
		settings.ProjectionKind = static_cast<CameraProjectionKind>(projection);
	}
	if (settings.ProjectionKind == CameraProjectionKind::Orthographic)
	{
		ImGui::DragFloat("Ortho height (m)", &settings.OrthographicHeightMeters, 0.1f, 0.001f, 1000000.0f, "%.3f", flags);
	}

	ImGui::SeparatorText("Navigation");
	CameraNavigationSettings& navigation = settings.Navigation;
	const float minimumSpeed = navigation.MinimumMoveSpeedMetersPerSecond;
	const float maximumSpeed = navigation.MaximumMoveSpeedMetersPerSecond;
	ImGui::DragFloat("Move speed (m/s)", &navigation.MoveSpeedMetersPerSecond, 0.01f, minimumSpeed, maximumSpeed, "%.4f", flags);
	ImGui::DragFloat("Rotation speed (deg/px)", &navigation.RotationSpeedDegreesPerPixel, 0.005f, 0.001f, 10.0f, "%.4f", flags);
	ImGui::Checkbox("Invert Y", &navigation.bInvertY);
}

void ViewportPanel::DrawCameraProperties()
{
	constexpr const char* popupId = "##ViewportCameraProperties";
	if (ImGui::Button(EditorGlyphs::Camera))
	{
		ImGui::OpenPopup(popupId);
	}
	ImGui::SetItemTooltip("Viewport camera and exposure");

	const float dpiScale = ImGui::GetStyle().FontScaleDpi;
	ImGui::SetNextWindowSizeConstraints(ImVec2(430.0f * dpiScale, 0.0f), ImVec2(560.0f * dpiScale, 720.0f * dpiScale));
	if (!ImGui::BeginPopup(popupId))
	{
		return;
	}

	EditorViewportSettingsState draft = m_settings.GetState();
	if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen))
	{
		EditProjectionAndNavigation(draft);
		const RenderViewportExtent extent = m_renderRequest.Extent;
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
	m_settings.Apply(draft);
	ImGui::EndPopup();
}
