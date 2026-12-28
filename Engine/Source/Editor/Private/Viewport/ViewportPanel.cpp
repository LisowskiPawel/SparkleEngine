// The editor viewport: where the user flies through the level and sees what the renderer produced.

#include "Viewport/ViewportPanel.h"

#include "GameFramework/Public/World/WorldReadView.h"
#include "Icons/EditorGlyphs.h"
#include "Platform/Public/Input/InputSystem.h"
#include "Renderer/Public/Renderer.h"
#include "Renderer/Public/UI/UiTextureHandle.h"
#include "RHI/Public/Diagnostics/RhiExternalCapture.h"
#include "Viewport/ViewportCaptureSettings.h"

#include <algorithm>

#include <imgui.h>
#include "EditorIconAssets.h"

ViewportPanel::ViewportPanel(InputSystem& inputSystem, const ConsoleVariableControlExecutor& variables, Renderer& renderer) :
	m_inputSystem(inputSystem),
	m_cameraInput(inputSystem),
	m_variables(variables),
	m_renderer(renderer)
{
}

void ViewportPanel::MoveToLevelCamera(const WorldReadView& world) noexcept
{
	{
		const WorldCameraReadData* active = world.GetActiveCamera();
		const bool bHasActive = static_cast<bool>(active);
		if (bHasActive)
		{
			const CameraDesc& camera = active->Description;
			m_navigation = {camera.Position, camera.YawRadians, camera.PitchRadians};
			m_camera.FovYDegrees = camera.FovYDegrees;
			m_camera.NearZ = camera.NearZ;
			m_camera.FarZ = camera.FarZ;
		}
	}
}

RenderViewCameraData ViewportPanel::UpdateCamera(const WorldReadView& world, float deltaSeconds)
{
	const CameraInputIntent intent = m_cameraInput.Collect();
	const EditorViewportSettingsState& settings = m_settings.GetState();
	const bool bExposureDiffers = m_renderRequest.Exposure != settings.Exposure;
	if (bExposureDiffers)
	{
		m_renderRequest.Exposure = settings.Exposure;
		++m_renderRequest.Generation;
	}

	const bool bWorldValid = world.IsValid();
	if (!bWorldValid)
	{
		return {};
	}

	const bool bHasSpeedStepCount = intent.SpeedStepCount != 0.0f;
	if (bHasSpeedStepCount)
	{
		EditorViewportSettingsState draft = settings;
		CameraNavigation::ApplySpeedSteps(draft.Navigation, intent.SpeedStepCount);
		m_settings.Apply(draft);
	}

	CameraNavigation::Apply(intent, settings.Navigation, deltaSeconds, m_navigation);
	m_camera.WorldPosition = m_navigation.Position;
	m_camera.WorldDirection = CameraNavigation::BuildDirection(m_navigation);
	m_camera.ProjectionKind = settings.ProjectionKind;
	m_camera.OrthographicHeightMeters = settings.OrthographicHeightMeters;
	return m_camera;
}

void ViewportPanel::UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept
{
	const float clampedWidth = (std::max) (MinimumExtent, availableWidth);
	const float clampedHeight = (std::max) (MinimumExtent, availableHeight);
	const RenderViewportExtent extent{static_cast<std::uint32_t>(clampedWidth), static_cast<std::uint32_t>(clampedHeight)};
	const bool bExtentDiffers = m_renderRequest.Extent != extent;
	if (bExtentDiffers)
	{
		m_renderRequest.Extent = extent;
		++m_renderRequest.Generation;
	}
}

static const std::array<std::uint8_t, 4096>& GetCaptureIcon(ExternalCaptureProvider provider) noexcept
{
	switch (provider)
	{
		case ExternalCaptureProvider::Pix:
			return EditorIconAssets::pix;
		case ExternalCaptureProvider::Nsight:
			return EditorIconAssets::nsight;
		case ExternalCaptureProvider::None:
		case ExternalCaptureProvider::RenderDoc:
			break;
	}

	return EditorIconAssets::renderdoc;
}

static void DrawGpuCapture(Renderer& renderer, EditorIconButton& icon, std::uint64_t viewportGeneration)
{
	const ExternalCaptureSnapshot snapshot = renderer.ObserveExternalCapture();
	const bool bIsNone = snapshot.Provider == ExternalCaptureProvider::None;
	if (bIsNone)
	{
		return;
	}

	ImGui::SameLine();
	ImGui::BeginDisabled(!CanRequestExternalCapture(snapshot.State));
	const auto& pixels = GetCaptureIcon(snapshot.Provider);
	const char* label = DescribeExternalCaptureTool(snapshot.Provider).Label.data();
	const bool bClicked = icon.Draw(label, pixels);
	const bool bScheduled = ImGui::GetFrameCount() == CVarEditorCaptureFrame.Get();
	const bool bApplyRequested = bClicked || bScheduled;
	if (bApplyRequested)
	{
		renderer.RequestExternalCapture(viewportGeneration);
	}

	ImGui::EndDisabled();
	const bool bIsItemHovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
	if (bIsItemHovered)
	{
		const char* separator = snapshot.ArtifactPath.empty() ? "" : "\n";
		ImGui::SetTooltip("GPU capture with %s\n%s%s%s", label, snapshot.Message.c_str(), separator, snapshot.ArtifactPath.c_str());
	}
}

void ViewportPanel::DrawToolbar(float width, std::string_view levelName, std::uint64_t displayedGeneration)
{
	const float dpiScale = ImGui::GetStyle().FontScaleDpi;
	const bool bWidthAtOrAboveLimit = width >= 480.0f * dpiScale;
	if (bWidthAtOrAboveLimit)
	{
		const std::string level = EditorGlyphs::Label(EditorGlyphs::Level, levelName.empty() ? "No level" : levelName);
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("%s", level.c_str());
		ImGui::SameLine();
	}

	DrawCameraProperties();
	ImGui::SameLine();
	DrawViewModeMenu(width < 760.0f * dpiScale);
	ImGui::SameLine();
	DrawShowMenu();
	ImGui::SameLine();
	DrawTimeOfDaySlider();
	DrawGpuCapture(m_renderer, m_captureIcon, displayedGeneration);

	const bool bIsWidthAtOrAboveLimit = width >= 760.0f * dpiScale;
	if (bIsWidthAtOrAboveLimit)
	{
		const ImGuiIO& io = ImGui::GetIO();
		ImGui::SameLine();
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("%.1f FPS  %.2f ms", io.Framerate, io.DeltaTime * 1000.0f);
	}
}

static void DrawViewportImage(const ViewportPresentationSnapshot& presentation, ImVec2 origin, ImVec2 available)
{
	const bool bExtentValid = presentation.Extent.IsValid();
	if (!bExtentValid)
	{
		ImGui::TextDisabled("Waiting for viewport output.");
		return;
	}

	const float imageWidth = static_cast<float>(presentation.Extent.Width);
	const float imageHeight = static_cast<float>(presentation.Extent.Height);
	const float scale = (std::min) (available.x / imageWidth, available.y / imageHeight);
	const bool bHasScale = scale > 0.0f;
	if (bHasScale)
	{
		const ImVec2 size(imageWidth * scale, imageHeight * scale);
		const ImVec2 topLeft(origin.x + (available.x - size.x) * 0.5f, origin.y + (available.y - size.y) * 0.5f);
		ImGui::SetCursorScreenPos(topLeft);
		ImGui::Image(static_cast<ImTextureID>(kViewportUiTexture.Value), size);
	}
}

void ViewportPanel::DrawViewportSurface(const ViewportPresentationSnapshot& presentation)
{
	const ImVec2 origin = ImGui::GetCursorScreenPos();
	const ImVec2 surface = ImGui::GetContentRegionAvail();
	UpdateRequestedExtent(surface.x, surface.y);
	DrawViewportImage(presentation, origin, surface);

	const bool bDrawable = surface.x > 0.0f && surface.y > 0.0f;

	// A window floating over the viewport, such as the settings, keeps the presses and the wheel aimed at it.
	const ImVec2 surfaceEnd(origin.x + surface.x, origin.y + surface.y);
	const bool bCovered = ImGui::IsMouseHoveringRect(origin, surfaceEnd, false) && !ImGui::IsWindowHovered();
	const bool bVisible = bDrawable && !bCovered;
	if (bVisible)
	{
		m_inputSystem.SetViewportInputRegion(origin.x, origin.y, surfaceEnd.x, surfaceEnd.y);
	}
}

void ViewportPanel::Draw(const ImVec2& position, const ImVec2& size, std::string_view levelName, const ViewportPresentationSnapshot& presentation)
{
	ImGui::SetNextWindowPos(position);
	ImGui::SetNextWindowSize(size);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings;
	const bool bVisible = ImGui::Begin("Viewport", nullptr, flags);

	// Only this window goes without padding: the menus of its toolbar keep theirs.
	ImGui::PopStyleVar();
	if (bVisible)
	{
		DrawToolbar(size.x, levelName, presentation.Generation);
		DrawViewportSurface(presentation);
	}

	ImGui::End();
}
