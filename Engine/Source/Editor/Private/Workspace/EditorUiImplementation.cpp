// The editor workspace: owns every panel and decides what one frame of the editor shows.

#include "Workspace/EditorUiImplementation.h"

#include "GameFramework/Public/Level/LevelSession.h"
#include "Platform/Public/Input/InputSystem.h"
#include "Scene/SceneInspectorPanel.h"

#include <imgui.h>

#include <algorithm>
#include <string_view>
#include <utility>

EditorUi::EditorUi(Window& window, InputSystem& input, GameWorld& world, LevelSession& levels, Renderer& renderer, EditorHostActions actions) :
	m_implementation(std::make_unique<EditorUiImplementation>(window, input, world, levels, renderer, std::move(actions)))
{
}

EditorUi::~EditorUi() noexcept = default;

RenderViewCameraData EditorUi::UpdateViewportCamera(float deltaSeconds)
{
	m_implementation->RefreshScene();
	auto& world = m_implementation->m_scene.GetWorld();
	auto updateViewportCamera = m_implementation->m_viewportPanel.UpdateCamera(world, deltaSeconds);
	return updateViewportCamera;
}

void EditorUi::AppendConsoleOutput(ConsoleOutputRecord record, bool bShowConsole)
{
	m_implementation->m_consolePanel.Append(std::move(record));
	if (bShowConsole)
	{
		m_implementation->m_consolePanel.RequestFocus();
	}
}

EditorFrame EditorUi::BuildFrame(const ViewportPresentationSnapshot& presentation)
{
	auto frame = m_implementation->BuildFrame(presentation);
	return frame;
}

EditorUiImplementation::EditorUiImplementation(Window& window, InputSystem& input, GameWorld& world, LevelSession& levels, Renderer& renderer, EditorHostActions actions) :
	m_imguiContext(window),
	m_consoleVariables(std::move(actions.ConsoleVariables)),
	m_consolePanel(
		ConsoleCommandActions{
			.Variables = m_consoleVariables,
			.CompileShaders = std::move(actions.CompileShaders),
			.ReloadShaders =
				[this]
			{
				m_bShaderReloadRequested = true;
				auto result = ConsoleOutputRecord::Success();
				return result;
			}}),
	m_scene(world),
	m_settingsPanel(m_consoleVariables, std::move(actions.RequestRestart)),
	m_sceneOutlinerPanel(m_scene),
	m_viewportPanel(input, m_consoleVariables, renderer),
	m_levelSession(levels),
	m_window(window),
	m_inputSystem(input)
{
}

EditorFrame EditorUiImplementation::BuildFrame(const ViewportPresentationSnapshot& presentation)
{
	const bool bMouseCaptured = m_inputSystem.IsMouseCaptured();
	m_imguiContext.BeginFrame(bMouseCaptured);

	EditorTransactionHistory& history = m_scene.GetHistory();
	const bool bIsMouseClicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
	if (bIsMouseClicked)
	{
		history.FinishInteraction();
	}

	RefreshScene();
	const bool bLevelChanging = m_levelSession.IsLevelChangeInProgress();
	HandleShortcuts(bLevelChanging);
	BeginInputRouting(bLevelChanging);
	const float menuHeight = DrawMenuBar();

	// Nothing in the panels can be changed while a level loads; the menu stays usable so another level can be requested.
	ImGui::BeginDisabled(bLevelChanging);
	DrawPanels(presentation, menuHeight);
	ImGui::EndDisabled();
	DrawLevelStatus(bLevelChanging);

	const bool bIsAnyItemActive = ImGui::IsAnyItemActive();
	if (!bIsAnyItemActive)
	{
		history.FinishInteraction();
	}

	UiRenderPacket ui = m_imguiContext.EndFrame();
	EditorFrame frame = {
		.Ui = std::move(ui),
		.Viewport = m_viewportPanel.GetRenderRequest(),
		.bCaptureViewport = std::exchange(m_bViewportCaptureRequested, false),
		.bReloadShaders = std::exchange(m_bShaderReloadRequested, false)};
	return frame;
}

void EditorUiImplementation::RefreshScene()
{
	const bool bCameraReplaced = m_scene.Refresh();
	if (bCameraReplaced)
	{
		auto& world = m_scene.GetWorld();
		m_viewportPanel.MoveToLevelCamera(world);
	}
}

void EditorUiImplementation::HandleShortcuts(bool bLevelChanging)
{
	const bool bWantsTextInput = ImGui::GetIO().WantTextInput;
	if (bWantsTextInput)
	{
		return;
	}

	const bool bKeyPressed = ImGui::IsKeyPressed(ImGuiKey_GraveAccent, false);
	if (bKeyPressed)
	{
		m_consolePanel.ToggleOpen();
	}

	const bool bSceneUnavailable = bLevelChanging || !m_scene.GetWorld().IsValid();
	if (bSceneUnavailable)
	{
		return;
	}

	EditorTransactionHistory& history = m_scene.GetHistory();
	const bool bIsShortcutPressed = ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal);
	if (bIsShortcutPressed)
	{
		history.Undo();
	}
	else
	{
		const bool bShortcutPressed = ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, ImGuiInputFlags_RouteGlobal);
		if (bShortcutPressed)
		{
			history.Redo();
		}
	}
}

void EditorUiImplementation::BeginInputRouting(bool bLevelChanging)
{
	const ImGuiIO& io = ImGui::GetIO();
	const bool bPopupOpen = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);

	// A press in the viewport must not hand the keyboard to the game while the user types in a text field.
	const bool bUiBlocksInput = bLevelChanging || bPopupOpen;
	const bool bGameInputBlocked = bUiBlocksInput || io.WantTextInput;

	// Keyboard navigation can claim a focused viewport even while camera look owns the pointer.
	const bool bUiKeyboardCapture = io.WantCaptureKeyboard && !m_inputSystem.IsMouseCaptured();
	m_inputSystem.BeginInputRoutingFrame(bGameInputBlocked, bUiKeyboardCapture);
}

enum class SidePanel : std::uint8_t
{
	Left,
	Right
};

// A side panel fills the height below the menu bar; the user resizes its width, which is returned through widthPixels.
static void BeginSidePanel(const char* title, SidePanel side, float topInsetPixels, float& widthPixels) noexcept
{
	const ImVec2 display = ImGui::GetIO().DisplaySize;
	const bool bLeft = side == SidePanel::Left;
	const float minWidth = bLeft ? 220.0f : 320.0f;
	const float maxFraction = bLeft ? 0.5f : 0.7f;
	const float maxWidth = (std::max) (minWidth + 1.0f, display.x * maxFraction);
	widthPixels = std::clamp(widthPixels, minWidth, maxWidth);

	const float height = (std::max) (1.0f, display.y - topInsetPixels);
	const float x = bLeft ? 0.0f : display.x - widthPixels;

	ImGui::SetNextWindowPos(ImVec2(x, topInsetPixels), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(widthPixels, height), ImGuiCond_Once);
	ImGui::SetNextWindowSizeConstraints(ImVec2(minWidth, height), ImVec2(maxWidth, height));
	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings;
	ImGui::Begin(title, nullptr, flags);
	widthPixels = ImGui::GetWindowWidth();
}

void EditorUiImplementation::DrawPanels(const ViewportPresentationSnapshot& presentation, float menuHeight)
{
	BeginSidePanel("Scene Outliner", SidePanel::Left, menuHeight, m_outlinerWidth);
	m_sceneOutlinerPanel.Draw();
	ImGui::End();

	const ImGuiIO& io = ImGui::GetIO();
	const float centerHeight = (std::max) (0.0f, io.DisplaySize.y - menuHeight);
	const float viewportWidth = (std::max) (ViewportPanel::MinimumExtent, io.DisplaySize.x - m_outlinerWidth - m_inspectorWidth);
	const float consoleHeight = m_consolePanel.GetDockHeight(centerHeight);
	const ImVec2 position(m_outlinerWidth, menuHeight);
	const ImVec2 size(viewportWidth, centerHeight - consoleHeight);
	const auto& activeLevelName = m_levelSession.GetActiveLevelName();
	m_viewportPanel.Draw(position, size, activeLevelName, presentation);
	const ImVec2 consolePosition(position.x, position.y + size.y);
	m_consolePanel.Draw(consolePosition, ImVec2(size.x, consoleHeight));

	BeginSidePanel("Inspector", SidePanel::Right, menuHeight, m_inspectorWidth);
	DrawSceneInspector(m_scene);
	ImGui::End();
	m_settingsPanel.Draw();
}

// Tells the user that a level is loading or why the last load failed.
void EditorUiImplementation::DrawLevelStatus(bool bLoading) noexcept
{
	const std::string_view diagnostic = m_levelSession.GetLastLoadDiagnostic();
	const bool bSkipDialog = !bLoading && diagnostic.empty();
	if (bSkipDialog)
	{
		return;
	}

	const ImGuiViewport& viewport = *ImGui::GetMainViewport();
	const float width = (std::min) (560.0f * ImGui::GetStyle().FontScaleDpi, viewport.WorkSize.x);
	const auto workCenter = viewport.GetWorkCenter();
	ImGui::SetNextWindowPos(workCenter, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(width, 0.0f));
	const char* title = bLoading ? "Loading level##LevelLoading" : "Level operation##LevelFailure";
	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse
		| ImGuiWindowFlags_NoFocusOnAppearing;
	bool bOpen = true;
	const bool bShowContent = ImGui::Begin(title, bLoading ? nullptr : &bOpen, flags) && !diagnostic.empty();
	if (bShowContent)
	{
		auto* const diagnosticData = diagnostic.data();
		ImGui::TextWrapped("%.*s", static_cast<int>(diagnostic.size()), diagnosticData);
	}

	ImGui::End();
	if (!bOpen)
	{
		m_levelSession.DismissLastLoadDiagnostic();
	}
}
