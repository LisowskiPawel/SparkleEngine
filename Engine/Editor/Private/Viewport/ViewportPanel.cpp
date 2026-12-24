#include "Viewport/ViewportPanel.h"
#include "Viewport/ViewportCameraProperties.h"
#include "Viewport/ViewportShowMenu.h"
#include "Viewport/ViewportViewModeMenu.h"
#include "Icons/EditorGlyphs.h"

#include "Workspace/EditorWorkspaceLayout.h"
#include "World/WorldReadView.h"

#include <algorithm>
#include <utility>

#include <imgui.h>
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
#include "EditorIconAssets.h"
#endif

ViewportPanel::ViewportPanel(const EngineRenderingSettingsState& defaults, const CVarControlExecutor& variables, [[maybe_unused]] EditorExternalCaptureCommands capture) :
	m_defaults(defaults),
	m_variables(variables)
	#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	,
	m_externalCapture(std::move(capture))
#endif
{
}

void ViewportPanel::SynchronizeWorld(const WorldReadView& world) noexcept
{
	const auto generation = world.GetGeneration();
	if (m_worldGeneration == generation)
	{
		return;
	}
	m_worldGeneration = generation;
	const auto cameras = world.GetCameras();
	if (!cameras.empty())
	{
		const auto* active = world.GetActiveCamera();
		const auto& camera = active ? active->Description : cameras.front().Description;
		m_navigation = {camera.position, camera.yawRadians, camera.pitchRadians};
		m_camera.FovYDegrees = camera.fovYDegrees;
		m_camera.NearZ = camera.nearZ;
		m_camera.FarZ = camera.farZ;
	}
}

RenderViewCameraData ViewportPanel::UpdateCamera(const WorldReadView& world, const CameraInputIntent& intent, float deltaSeconds)
{
	const auto& settings = m_settings.GetState();
	if (m_renderRequest.Exposure != settings.Exposure)
	{
		m_renderRequest.Exposure = settings.Exposure;
		++m_renderRequest.Generation;
	}
	if (!world.IsValid())
	{
		return {};
	}

	SynchronizeWorld(world);
	if (intent.SpeedStepCount != 0.0f)
	{
		auto draft = settings;
		CameraNavigation::ApplySpeedSteps(draft.Navigation, intent.SpeedStepCount);
		m_settings.Apply(draft);
	}
	(void) CameraNavigation::Apply(intent, settings.Navigation, deltaSeconds, m_navigation);
	m_camera.Position = m_navigation.Position;
	m_camera.Direction = CameraNavigation::BuildDirection(m_navigation);
	m_camera.ProjectionKind = settings.ProjectionKind;
	m_camera.OrthographicHeightMeters = settings.OrthographicHeightMeters;
	return m_camera;
}

void ViewportPanel::UpdateRequestedExtent(float availableWidth, float availableHeight) noexcept
{
	const float clampedWidth = (std::max)(EditorWorkspaceLayout::MinimumViewportExtent, availableWidth);
	const float clampedHeight = (std::max)(EditorWorkspaceLayout::MinimumViewportExtent, availableHeight);
	const RenderViewportExtent extent{static_cast<std::uint32_t>(clampedWidth), static_cast<std::uint32_t>(clampedHeight)};
	if (m_renderRequest.Extent != extent)
	{
		m_renderRequest.Extent = extent;
		++m_renderRequest.Generation;
	}
}

#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
static void DrawGpuCapture(const EditorExternalCaptureCommands& commands, EditorIconService& icon, std::uint64_t viewportGeneration, bool bDisableInteraction)
{
	if (!commands.Observe || !commands.Request)
	{
		return;
	}

	const auto snapshot = commands.Observe();
	if (snapshot.Provider == ExternalCaptureProvider::None)
	{
		return;
	}

	ImGui::SameLine();
	ImGui::BeginDisabled(bDisableInteraction || !CanRequestExternalCapture(snapshot.State));
	const auto& pixels = snapshot.Provider == ExternalCaptureProvider::Pix ? EditorIconAssets::pix : EditorIconAssets::renderdoc;
	const char* label = DescribeExternalCaptureTool(snapshot.Provider).Label.data();
	if (icon.DrawButton(label, pixels))
	{
		commands.Request(viewportGeneration);
	}
	ImGui::EndDisabled();
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
	{
		const char* separator = snapshot.ArtifactPath.empty() ? "" : "\n";
		ImGui::SetTooltip("GPU capture with %s\n%s%s%s", label, snapshot.Message.c_str(), separator, snapshot.ArtifactPath.c_str());
	}
}
#endif

void ViewportPanel::DrawToolbar(float width, std::string_view levelName, std::uint64_t displayedGeneration, bool bDisableInteraction)
{
	const float dpiScale = ImGui::GetStyle().FontScaleDpi;
	if (width >= 480.0f * dpiScale)
	{
		const std::string level = EditorGlyphs::Label(EditorGlyphs::Level, levelName.empty() ? "No level" : levelName);
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("%s", level.c_str());
		ImGui::SameLine();
	}
	ViewportCameraProperties::Draw(m_settings, m_defaults, m_renderRequest.Extent, bDisableInteraction);
	ImGui::SameLine();
	const auto mode = DrawViewportViewModeMenu(m_renderRequest.ViewMode, bDisableInteraction, width < 760.0f * dpiScale);
	if (mode && m_renderRequest.ViewMode != *mode)
	{
		m_renderRequest.ViewMode = *mode;
		++m_renderRequest.Generation;
	}
	ImGui::SameLine();
	DrawViewportShowMenu(m_variables, bDisableInteraction, m_showError);
	#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	DrawGpuCapture(m_externalCapture, m_captureIcon, displayedGeneration, bDisableInteraction);
	#endif

	if (width >= 760.0f * dpiScale)
	{
		const auto& io = ImGui::GetIO();
		ImGui::SameLine();
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("%.1f FPS  %.2f ms", io.Framerate, io.DeltaTime * 1000.0f);
	}
}

static void DrawViewportImage(const ViewportPresentationSnapshot& presentation, ImVec2 origin, ImVec2 available)
{
	if (!presentation.Texture || !presentation.Extent.IsValid())
	{
		ImGui::TextDisabled("Waiting for viewport output.");
		return;
	}

	const float imageWidth = static_cast<float>(presentation.Extent.Width);
	const float imageHeight = static_cast<float>(presentation.Extent.Height);
	const float scale = (std::min)(available.x / imageWidth, available.y / imageHeight);
	if (scale > 0.0f)
	{
		const ImVec2 size(imageWidth * scale, imageHeight * scale);
		const ImVec2 topLeft(origin.x + (available.x - size.x) * 0.5f, origin.y + (available.y - size.y) * 0.5f);
		ImGui::SetCursorScreenPos(topLeft);
		ImGui::Image(static_cast<ImTextureID>(presentation.Texture.Pack()), size);
	}
}

std::optional<ViewportInputBounds> ViewportPanel::DrawViewportSurface(const ViewportPresentationSnapshot& presentation, bool bDisableInteraction)
{
	const ImVec2 origin = ImGui::GetCursorScreenPos();
	const ImVec2 surface = ImGui::GetContentRegionAvail();
	UpdateRequestedExtent(surface.x, surface.y);

	ImGui::BeginDisabled(bDisableInteraction);
	DrawViewportImage(presentation, origin, surface);
	ImGui::EndDisabled();
	const bool bDrawable = surface.x > 0.0f && surface.y > 0.0f;
	if (!bDrawable)
	{
		return std::nullopt;
	}
	return ViewportInputBounds{.Left = origin.x, .Top = origin.y, .Right = origin.x + surface.x, .Bottom = origin.y + surface.y};
}

std::optional<ViewportInputBounds> ViewportPanel::Draw(
	const ImVec2& position,
	const ImVec2& size,
	std::string_view levelName,
	const ViewportPresentationSnapshot& presentation,
	bool bDisableInteraction)
{
	ImGui::SetNextWindowPos(position);
	ImGui::SetNextWindowSize(size);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings;

	std::optional<ViewportInputBounds> bounds;
	if (ImGui::Begin("Viewport", nullptr, flags))
	{
		DrawToolbar(size.x, levelName, presentation.Generation, bDisableInteraction);
		bounds = DrawViewportSurface(presentation, bDisableInteraction);
	}
	ImGui::End();
	ImGui::PopStyleVar();
	return bounds;
}
