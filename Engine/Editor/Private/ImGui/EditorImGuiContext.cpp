#include "ImGui/EditorImGuiContext.h"

#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Icons/EditorGlyphs.h"
#include "Window/Window.h"
#include "Window/SdlWindowInterop.h"
#include "Input/InputSystem.h"

#include <backends/imgui_impl_sdl3.h>
#include <SDL3/SDL.h>
#include <imgui.h>

#include <filesystem>
#include <stdexcept>
#include <utility>

EditorImGuiContext::EditorImGuiContext(Window& window, InputSystem& inputSystem) noexcept :
	m_window(window),
	m_inputSystem(inputSystem)
{
}

EditorImGuiContext::~EditorImGuiContext() noexcept
{
	UnsubscribeFromWindowEvents();
	if (m_bPlatformInitialized)
	{
		ImGui_ImplSDL3_Shutdown();
	}
	if (m_context != nullptr)
	{
		ImGui::DestroyContext(m_context);
	}
}

void EditorImGuiContext::Initialize(std::function<void()> toggleConsole)
{
	IMGUI_CHECKVERSION();
	m_context = ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	const Filesystem::ProductUserStatePaths& userState = Filesystem::GetProductUserStatePaths();
	m_iniPath = (userState.SettingsRoot / "EditorLayout.ini").string();
	io.IniFilename = m_iniPath.c_str();
	io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures;
	io.Fonts->TexDesiredFormat = ImTextureFormat_RGBA32;
	io.BackendRendererName = "Sparkle.UiRenderPacket";
	constexpr float bodySizePixels = 14.0f;
	constexpr const char* font = "C:/Windows/Fonts/segoeui.ttf";
	std::error_code fileError;
	if (std::filesystem::is_regular_file(font, fileError))
	{
		io.FontDefault = io.Fonts->AddFontFromFileTTF(font, bodySizePixels);
	}
	if (!io.FontDefault)
	{
		ImFontConfig bodyConfig;
		bodyConfig.SizePixels = bodySizePixels;
		io.FontDefault = io.Fonts->AddFontDefault(&bodyConfig);
	}

	EditorGlyphs::MergeIntoDefaultFont(bodySizePixels);
	ApplyDpiScale(m_window.GetDpiScale());
	m_bPlatformInitialized = ImGui_ImplSDL3_InitForOther(GetSdlWindow(m_window));
	if (!m_bPlatformInitialized)
	{
		throw std::runtime_error("Editor platform backend initialization failed.");
	}
	ImGui_ImplSDL3_SetGamepadMode(ImGui_ImplSDL3_GamepadMode_Manual, nullptr, 0);

	m_toggleConsole = std::move(toggleConsole);
	auto& events = GetSdlWindowEvents(m_window);
	m_windowEventHandle = events.Subscribe([this](const SdlWindowEvent& event) { HandleWindowEvent(event); });
	m_windowDpiScaleHandle = m_window.OnDpiScaleChanged.Subscribe([this](float scale) { ApplyDpiScale(scale); });
	m_windowCancellationHandle = m_window.OnInputCanceled.Subscribe([this](InputCancellation cancellation) { CancelInput(cancellation); });
}

void EditorImGuiContext::ApplyDpiScale(float dpiScale) noexcept
{
	ImGuiStyle& style = ImGui::GetStyle();
	style = ImGuiStyle{};
	style.WindowPadding = ImVec2(8.0f, 8.0f);
	style.FramePadding = ImVec2(6.0f, 3.0f);
	style.CellPadding = ImVec2(4.0f, 3.0f);
	style.ItemSpacing = ImVec2(6.0f, 4.0f);
	style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
	style.WindowRounding = 0.0f;
	style.ChildRounding = 0.0f;
	style.FrameRounding = 2.0f;
	style.PopupRounding = 2.0f;
	style.ScrollbarRounding = 2.0f;
	style.GrabRounding = 2.0f;
	style.TabRounding = 2.0f;
	style.WindowBorderSize = 0.0f;
	style.ChildBorderSize = 0.0f;
	style.FrameBorderSize = 0.0f;
	style.IndentSpacing = 12.0f;
	style.ScrollbarSize = 10.0f;

	ImVec4* colors = style.Colors;
	colors[ImGuiCol_MenuBarBg] = ImVec4(0.09f, 0.09f, 0.10f, 1.0f);
	colors[ImGuiCol_Text] = ImVec4(0.86f, 0.88f, 0.91f, 1.0f);
	colors[ImGuiCol_TextDisabled] = ImVec4(0.56f, 0.59f, 0.64f, 1.0f);
	colors[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.11f, 0.12f, 1.0f);
	colors[ImGuiCol_ChildBg] = ImVec4(0.14f, 0.14f, 0.15f, 1.0f);
	colors[ImGuiCol_PopupBg] = ImVec4(0.13f, 0.13f, 0.14f, 1.0f);
	colors[ImGuiCol_Border] = ImVec4(0.23f, 0.24f, 0.27f, 1.0f);
	colors[ImGuiCol_FrameBg] = ImVec4(0.19f, 0.20f, 0.22f, 1.0f);
	colors[ImGuiCol_FrameBgHovered] = ImVec4(0.23f, 0.25f, 0.28f, 1.0f);
	colors[ImGuiCol_FrameBgActive] = ImVec4(0.19f, 0.30f, 0.46f, 1.0f);
	colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.09f, 0.10f, 1.0f);
	colors[ImGuiCol_TitleBgActive] = ImVec4(0.09f, 0.09f, 0.10f, 1.0f);
	colors[ImGuiCol_Header] = ImVec4(0.17f, 0.18f, 0.20f, 1.0f);
	colors[ImGuiCol_HeaderHovered] = ImVec4(0.21f, 0.23f, 0.27f, 1.0f);
	colors[ImGuiCol_HeaderActive] = ImVec4(0.23f, 0.32f, 0.46f, 1.0f);
	colors[ImGuiCol_Button] = ImVec4(0.21f, 0.22f, 0.24f, 1.0f);
	colors[ImGuiCol_ButtonHovered] = ImVec4(0.25f, 0.27f, 0.30f, 1.0f);
	colors[ImGuiCol_ButtonActive] = ImVec4(0.16f, 0.32f, 0.52f, 1.0f);
	colors[ImGuiCol_Separator] = ImVec4(0.25f, 0.26f, 0.29f, 1.0f);
	colors[ImGuiCol_Tab] = ImVec4(0.14f, 0.14f, 0.16f, 1.0f);
	colors[ImGuiCol_TabHovered] = ImVec4(0.20f, 0.21f, 0.24f, 1.0f);
	colors[ImGuiCol_TabActive] = ImVec4(0.20f, 0.28f, 0.41f, 1.0f);
	colors[ImGuiCol_CheckMark] = ImVec4(0.33f, 0.60f, 0.95f, 1.0f);
	colors[ImGuiCol_SliderGrab] = ImVec4(0.33f, 0.60f, 0.95f, 1.0f);
	colors[ImGuiCol_SliderGrabActive] = ImVec4(0.46f, 0.71f, 1.0f, 1.0f);
	colors[ImGuiCol_TextSelectedBg] = ImVec4(0.18f, 0.36f, 0.60f, 0.35f);
	style.FontScaleDpi = dpiScale;
	style.ScaleAllSizes(dpiScale);
}

void EditorImGuiContext::UnsubscribeFromWindowEvents() noexcept
{
	m_windowCancellationHandle.reset();
	m_windowDpiScaleHandle.reset();
	m_windowEventHandle.reset();
	m_toggleConsole = {};
}

void EditorImGuiContext::CancelInput(InputCancellation cancellation) noexcept
{
	if (!m_bPlatformInitialized)
	{
		return;
	}
	// Clear the stock backend's drag bookkeeping through its public event contract.
	// These UI releases do not pass through Core and cannot duplicate logical routed releases.
	SDL_Event release{};
	release.type = SDL_EVENT_MOUSE_BUTTON_UP;
	release.button.windowID = SDL_GetWindowID(GetSdlWindow(m_window));
	for (Uint8 button = SDL_BUTTON_LEFT; button <= SDL_BUTTON_X2; ++button)
	{
		release.button.button = button;
		ImGui_ImplSDL3_ProcessEvent(&release);
	}
	if (cancellation == InputCancellation::All)
	{
		ImGuiIO& io = ImGui::GetIO();
		io.AddFocusEvent(false);
		if (SDL_GetKeyboardFocus() == GetSdlWindow(m_window))
		{
			io.AddFocusEvent(true);
		}
	}
	m_bSuppressShortcutText = false;
}

void EditorImGuiContext::HandleWindowEvent(const SdlWindowEvent& message)
{
	if (!m_bPlatformInitialized || message.IsCanceled())
	{
		return;
	}
	const SDL_Event& event = message.Value;
	if (event.type == SDL_EVENT_KEY_DOWN)
	{
		m_bSuppressShortcutText = false;
		const bool bShortcutKey = event.key.scancode == SDL_SCANCODE_GRAVE && !event.key.repeat;
		const bool bAcceptShortcut = !ImGui::GetIO().WantTextInput && static_cast<bool>(m_toggleConsole);
		if (bShortcutKey && bAcceptShortcut)
		{
			m_toggleConsole();
			m_bSuppressShortcutText = true;
			return;
		}
	}
	if (event.type == SDL_EVENT_TEXT_INPUT && m_bSuppressShortcutText)
	{
		m_bSuppressShortcutText = false;
		const std::string_view text(event.text.text);
		if (text == "`" || text == "~")
		{
			return;
		}
	}
	ImGui_ImplSDL3_ProcessEvent(&event);
}

void EditorImGuiContext::BeginFrame(float deltaSeconds)
{
	ImGuiIO& io = ImGui::GetIO();
	if (m_inputSystem.IsMouseCaptured())
	{
		io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
	}
	else
	{
		io.ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange;
	}
	m_bSuppressShortcutText = false;
	io.DeltaTime = deltaSeconds;
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();
}
