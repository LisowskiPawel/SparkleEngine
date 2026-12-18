#include "PCH.h"

#include "Viewport/ViewportCameraProperties.h"

#include "Icons/EditorIcon.h"
#include "Settings/Rendering/ExposureSettingsEditor.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "Viewport/EditorViewportSettings.h"

#include <imgui.h>

#include <cfloat>
#include <initializer_list>
#include <string>

namespace ViewportCameraProperties
{
	bool BeginPropertiesTable() noexcept
	{
		if (!ImGui::BeginTable("##ViewportCameraCore", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_BordersInnerH))
		{
			return false;
		}
		const float labelWidth = 175.0f * ImGui::GetStyle().FontScaleDpi;
		ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, labelWidth);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
		return true;
	}

	void BeginPropertyRow(const char* label) noexcept
	{
		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(0);
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(label);
		ImGui::TableSetColumnIndex(1);
	}

	void DrawFloat(const char* id, const char* label, float& value, float speed, float minimum, float maximum, const char* format, ImGuiSliderFlags flags = ImGuiSliderFlags_None) noexcept
	{
		BeginPropertyRow(label);
		ImGui::SetNextItemWidth(-FLT_MIN);
		ImGui::DragFloat(id, &value, speed, minimum, maximum, format, flags);
	}

	constexpr const char* popupId = "##ViewportCameraProperties";

	const char* ProjectionLabel(CameraProjectionKind projection) noexcept
	{
		return projection == CameraProjectionKind::Orthographic ? "Orthographic" : "Perspective";
	}

	void DrawProjection(CameraProjectionKind& projection) noexcept
	{
		BeginPropertyRow("Projection");
		ImGui::SetNextItemWidth(-FLT_MIN);
		if (ImGui::BeginCombo("##ViewportProjection", ProjectionLabel(projection)))
		{
			for (const CameraProjectionKind option : {CameraProjectionKind::Perspective, CameraProjectionKind::Orthographic})
			{
				if (ImGui::Selectable(ProjectionLabel(option), projection == option))
				{
					projection = option;
				}
			}
			ImGui::EndCombo();
		}
	}

	void DrawNavigation(CameraNavigationSettings& navigation) noexcept
	{
		DrawFloat(
		    "##ViewportMoveSpeed",
		    "Move speed (m/s)",
		    navigation.MoveSpeedMetersPerSecond,
		    0.01f,
		    navigation.MinimumMoveSpeedMetersPerSecond,
		    navigation.MaximumMoveSpeedMetersPerSecond,
		    "%.4f",
		    ImGuiSliderFlags_Logarithmic);

		DrawFloat("##ViewportRotationSpeed", "Rotation speed (deg/px)", navigation.RotationSpeedDegreesPerPixel, 0.005f, 0.001f, 10.0f, "%.4f", ImGuiSliderFlags_Logarithmic);
		BeginPropertyRow("Invert Y");
		ImGui::Checkbox("##ViewportInvertY", &navigation.bInvertY);
	}

	void DrawCameraProperties(EditorViewportSettingsState& settings) noexcept
	{
		ImGui::TextDisabled("Viewport Camera");
		ImGui::Separator();
		if (!BeginPropertiesTable())
		{
			return;
		}
		DrawProjection(settings.ProjectionKind);
		DrawNavigation(settings.Navigation);
		if (settings.ProjectionKind == CameraProjectionKind::Orthographic)
		{
			DrawFloat("##ViewportOrthographicHeight", "Ortho height (m)", settings.OrthographicHeightMeters, 0.1f, 0.001f, 1000000.0f, "%.3f", ImGuiSliderFlags_Logarithmic);
		}
		ImGui::EndTable();
	}

	static void DrawPopup(EditorViewportSettings& settings, const EngineRenderingSettingsState& renderingDefaults, bool bDisableInteraction) noexcept
	{
		const float dpiScale = ImGui::GetStyle().FontScaleDpi;
		ImGui::SetNextWindowSizeConstraints(ImVec2(430.0f * dpiScale, 0.0f), ImVec2(560.0f * dpiScale, 720.0f * dpiScale));
		if (!ImGui::BeginPopup(popupId))
		{
			return;
		}
		if (bDisableInteraction)
		{
			ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
			return;
		}

		EditorViewportSettingsState draft = settings.GetState();
		DrawCameraProperties(draft);
		ImGui::Spacing();
		ImGui::TextDisabled("Exposure");
		ImGui::TextWrapped("Unchecked properties use the current renderer defaults.");
		ExposureSettingsEditor::DrawOverrides(draft.Exposure, renderingDefaults);
		if (draft != settings.GetState())
		{
			settings.Apply(draft);
		}
		ImGui::EndPopup();
	}
}

void ViewportCameraProperties::Draw(EditorViewportSettings& settings, const EngineRenderingSettingsState& renderingDefaults, bool bDisableInteraction, bool bCompact) noexcept
{
	const char* projectionLabel = ProjectionLabel(settings.GetState().ProjectionKind);
	const auto icon = EditorIcons::EditorIcon::Camera;
	const std::string cameraText = bCompact ? EditorIcons::GetEditorIconGlyph(icon) : EditorIcons::MakeIconLabel(icon, projectionLabel);
	const std::string cameraLabel = cameraText + "##ViewportCameraPropertiesButton";

	ImGui::BeginDisabled(bDisableInteraction);
	if (ImGui::Button(cameraLabel.c_str()))
	{
		ImGui::OpenPopup(popupId);
	}
	if (bCompact && ImGui::IsItemHovered())
	{
		ImGui::SetTooltip("Camera properties (%s)", projectionLabel);
	}
	ImGui::EndDisabled();
	DrawPopup(settings, renderingDefaults, bDisableInteraction);
}
