#include "Viewport/ViewportCameraProperties.h"

#include "Icons/EditorIcon.h"
#include "Settings/Rendering/ExposureSettingsEditor.h"
#include "Settings/Rendering/RenderingSettingsUi.h"
#include "Viewport/EditorViewportSettings.h"

#include <imgui.h>

namespace ViewportCameraProperties
{
	constexpr const char* popupId = "##ViewportCameraProperties";

	void DrawCameraProperties(EditorViewportSettingsState& settings)
	{
		using RenderingSettingsUi::ComboOption;
		constexpr ComboOption<CameraProjectionKind> projections[] = {{"Perspective", CameraProjectionKind::Perspective}, {"Orthographic", CameraProjectionKind::Orthographic}};

		RenderingSettingsUi::SelectOption("Projection", settings.ProjectionKind, projections);

		auto& navigation = settings.Navigation;
		const float minimumSpeed = navigation.MinimumMoveSpeedMetersPerSecond;
		const float maximumSpeed = navigation.MaximumMoveSpeedMetersPerSecond;
		constexpr ImGuiSliderFlags flags = ImGuiSliderFlags_Logarithmic;
		ImGui::DragFloat("Move speed (m/s)", &navigation.MoveSpeedMetersPerSecond, 0.01f, minimumSpeed, maximumSpeed, "%.4f", flags);
		ImGui::DragFloat("Rotation speed (deg/px)", &navigation.RotationSpeedDegreesPerPixel, 0.005f, 0.001f, 10.0f, "%.4f", flags);
		ImGui::Checkbox("Invert Y", &navigation.bInvertY);
		if (settings.ProjectionKind == CameraProjectionKind::Orthographic)
		{
			ImGui::DragFloat("Ortho height (m)", &settings.OrthographicHeightMeters, 0.1f, 0.001f, 1000000.0f, "%.3f", flags);
		}
	}
}

void ViewportCameraProperties::Draw(EditorViewportSettings& settings, const EngineRenderingSettingsState& renderingDefaults, bool bDisableInteraction)
{
	ImGui::BeginDisabled(bDisableInteraction);
	if (ImGui::Button(EditorIcons::GetEditorIconGlyph(EditorIcons::EditorIcon::Camera)))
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
			DrawCameraProperties(draft);
			ImGui::SeparatorText("Exposure");
			ExposureSettingsEditor::DrawOverrides(draft.Exposure, renderingDefaults);
			settings.Apply(draft);
		}
		ImGui::EndPopup();
	}
}
