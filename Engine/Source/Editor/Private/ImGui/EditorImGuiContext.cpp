// The editor's immediate-mode UI session: its look, its fonts, the window input it reacts to and the frame it hands the renderer.

#include "ImGui/EditorImGuiContext.h"

#include "Assets/Public/Workspace/UserStatePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Icons/EditorGlyphs.h"
#include "Platform/Public/Window/Window.h"
#include "Platform/Public/Window/SdlWindowInterop.h"

#include <backends/imgui_impl_sdl3.h>
#include <SDL3/SDL.h>
#include <imgui.h>

#include <filesystem>
#include <span>
#include <stdexcept>

static void AppendTextureUpload(UiTextureUpdates& updates, const ImTextureData& texture, UiTextureHandle handle)
{
	IM_ASSERT(texture.Format == ImTextureFormat_RGBA32);
	const auto sizeInBytes = texture.GetSizeInBytes();
	const std::span<const std::byte> pixels = std::as_bytes(std::span(texture.Pixels, static_cast<std::size_t>(sizeInBytes)));
	updates.Uploads.push_back(
		{.Texture = handle,
			.Width = static_cast<std::uint32_t>(texture.Width),
			.Height = static_cast<std::uint32_t>(texture.Height),
			.PixelOffset = static_cast<std::uint32_t>(updates.Pixels.size()),
			.PixelCount = static_cast<std::uint32_t>(pixels.size())});
	updates.Pixels.insert(updates.Pixels.end(), pixels.begin(), pixels.end());
}

static void AppendTextureUpdates(UiTextureUpdates& updates, const ImVector<ImTextureData*>& textures)
{
	for (ImTextureData* texture : textures)
	{
		const UiTextureHandle handle{static_cast<std::uint64_t>(texture->UniqueID)};
		const bool bDestroyRequested = texture->Status == ImTextureStatus_WantDestroy;
		if (bDestroyRequested)
		{
			updates.Releases.push_back(handle);
			texture->SetTexID(ImTextureID_Invalid);
			texture->SetStatus(ImTextureStatus_Destroyed);
		}
		else
		{
			const bool bNeedsUpload = texture->Status == ImTextureStatus_WantCreate || texture->Status == ImTextureStatus_WantUpdates;
			if (bNeedsUpload)
			{
				AppendTextureUpload(updates, *texture, handle);
				texture->SetTexID(static_cast<ImTextureID>(handle.Value));
				texture->SetStatus(ImTextureStatus_OK);
			}
		}
	}
}

static void AppendDrawList(UiDrawData& draw, const ImDrawList& drawList)
{
	const auto vertexBase = static_cast<std::int32_t>(draw.Vertices.size());
	const auto indexBase = static_cast<std::uint32_t>(draw.Indices.size());

	for (const ImDrawVert& vertex : drawList.VtxBuffer)
	{
		draw.Vertices.push_back(UiDrawVertex{.Position = {vertex.pos.x, vertex.pos.y}, .Uv = {vertex.uv.x, vertex.uv.y}, .Color = vertex.col});
	}

	draw.Indices.insert(draw.Indices.end(), drawList.IdxBuffer.begin(), drawList.IdxBuffer.end());
	for (const ImDrawCmd& command : drawList.CmdBuffer)
	{
		const auto textureId = command.GetTexID();
		draw.Commands.push_back(
			UiDrawCommand{
				.ClipRect = {command.ClipRect.x, command.ClipRect.y, command.ClipRect.z, command.ClipRect.w},
				.TextureHandle = {static_cast<std::uint64_t>(textureId)},
				.ElementCount = command.ElemCount,
				.IndexOffset = indexBase + command.IdxOffset,
				.VertexOffset = vertexBase + static_cast<std::int32_t>(command.VtxOffset),
				.Kind = command.UserCallback == ImDrawCallback_ResetRenderState ? UiDrawCommandKind::ResetRenderState : UiDrawCommandKind::Draw});
	}
}

EditorImGuiContext::EditorImGuiContext(Window& window) :
	m_window(window)
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	const std::filesystem::path layoutPath = Filesystem::GetUserStateRootPath() / "Settings" / "EditorLayout.ini";
	const auto& nativeLayoutPath = layoutPath.native();
	m_iniPath = Strings::ToNarrow(nativeLayoutPath);
	io.IniFilename = m_iniPath.c_str();
	io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures;
	io.Fonts->TexDesiredFormat = ImTextureFormat_RGBA32;
	io.BackendRendererName = "Sparkle.UiRenderPacket";
	constexpr float bodySizePixels = 14.0f;
	constexpr const char* font = "C:/Windows/Fonts/segoeui.ttf";
	std::error_code fileError;
	const bool bIsRegularFile = std::filesystem::is_regular_file(font, fileError);
	if (bIsRegularFile)
	{
		io.FontDefault = io.Fonts->AddFontFromFileTTF(font, bodySizePixels);
	}

	const bool bHasFontDefault = static_cast<bool>(io.FontDefault);
	if (!bHasFontDefault)
	{
		ImFontConfig bodyConfig;
		bodyConfig.SizePixels = bodySizePixels;
		io.FontDefault = io.Fonts->AddFontDefault(&bodyConfig);
	}

	EditorGlyphs::MergeIntoDefaultFont(bodySizePixels);
	const auto dpiScale = m_window.GetDpiScale();
	ApplyDpiScale(dpiScale);

	const auto sdlWindow = GetSdlWindow(m_window);
	const bool bImGuiImplSDL3InitForOther = ImGui_ImplSDL3_InitForOther(sdlWindow);
	if (!bImGuiImplSDL3InitForOther)
	{
		ImGui::DestroyContext();
		throw std::runtime_error("Editor platform backend initialization failed.");
	}

	ImGui_ImplSDL3_SetGamepadMode(ImGui_ImplSDL3_GamepadMode_Manual, nullptr, 0);

	m_windowEventHandle = GetSdlWindowEvents(m_window).Subscribe(
		[](const SdlWindowEvent& event)
		{
			const bool bIsCanceled = event.IsCanceled();
			if (!bIsCanceled)
			{
				ImGui_ImplSDL3_ProcessEvent(&event.Value);
			}
		});
	m_windowDpiScaleHandle = m_window.OnDpiScaleChanged.Subscribe([this](float scale) { ApplyDpiScale(scale); });
	m_windowCancellationHandle = m_window.OnInputCanceled.Subscribe([this](InputCancellation cancellation) { CancelInput(cancellation); });
}

EditorImGuiContext::~EditorImGuiContext() noexcept
{
	m_windowCancellationHandle.reset();
	m_windowDpiScaleHandle.reset();
	m_windowEventHandle.reset();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();
}

void EditorImGuiContext::ApplyDpiScale(float dpiScale) noexcept
{
	ImGuiStyle& style = ImGui::GetStyle();
	style = ImGuiStyle{};
	style.FramePadding = ImVec2(6.0f, 3.0f);
	style.CellPadding = ImVec2(4.0f, 3.0f);
	style.ItemSpacing = ImVec2(6.0f, 4.0f);
	style.FrameRounding = 2.0f;
	style.PopupRounding = 2.0f;
	style.ScrollbarRounding = 2.0f;
	style.GrabRounding = 2.0f;
	style.TabRounding = 2.0f;
	style.WindowBorderSize = 0.0f;
	style.ChildBorderSize = 0.0f;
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

void EditorImGuiContext::CancelInput(InputCancellation cancellation) noexcept
{
	// Clear the stock backend's drag bookkeeping through its public event contract.
	// These UI releases do not pass through Core and cannot duplicate logical routed releases.
	SDL_Event release{};
	release.type = SDL_EVENT_MOUSE_BUTTON_UP;

	const auto sdlWindow = GetSdlWindow(m_window);
	release.button.windowID = SDL_GetWindowID(sdlWindow);

	for (Uint8 button = SDL_BUTTON_LEFT; button <= SDL_BUTTON_X2; ++button)
	{
		release.button.button = button;
		ImGui_ImplSDL3_ProcessEvent(&release);
	}

	const bool bIsAll = cancellation == InputCancellation::All;
	if (bIsAll)
	{
		ImGuiIO& io = ImGui::GetIO();
		io.AddFocusEvent(false);

		const bool bSDLGetKeyboardFocusMatches = SDL_GetKeyboardFocus() == GetSdlWindow(m_window);
		if (bSDLGetKeyboardFocusMatches)
		{
			io.AddFocusEvent(true);
		}
	}
}

void EditorImGuiContext::BeginFrame(bool bMouseCaptured)
{
	// While the camera owns the mouse its flight keys must not also move the UI's keyboard selection.
	ImGuiConfigFlags& flags = ImGui::GetIO().ConfigFlags;
	flags &= ~(ImGuiConfigFlags_NoMouseCursorChange | ImGuiConfigFlags_NavEnableKeyboard);
	flags |= bMouseCaptured ? ImGuiConfigFlags_NoMouseCursorChange : ImGuiConfigFlags_NavEnableKeyboard;
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();
}

UiRenderPacket EditorImGuiContext::EndFrame()
{
	ImGui::Render();
	const ImDrawData& drawData = *ImGui::GetDrawData();
	UiRenderPacket packet;
	AppendTextureUpdates(packet.Textures, *drawData.Textures);

	UiDrawData& draw = packet.Draw;
	draw.DisplayPosition = {drawData.DisplayPos.x, drawData.DisplayPos.y};
	draw.DisplaySize = {drawData.DisplaySize.x, drawData.DisplaySize.y};
	draw.FramebufferScale = {drawData.FramebufferScale.x, drawData.FramebufferScale.y};
	draw.Vertices.reserve(drawData.TotalVtxCount);
	draw.Indices.reserve(drawData.TotalIdxCount);
	for (const ImDrawList* drawList : drawData.CmdLists)
	{
		AppendDrawList(draw, *drawList);
	}

	return packet;
}
