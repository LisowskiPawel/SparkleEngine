#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Style/SparkleUiTheme.h"

#include <filesystem>
#include <string>

#include <imgui.h>

namespace SparkleUiTheme
{
	void ApplyEditorialDarkTheme()
	{
		ImGuiStyle& style = ImGui::GetStyle();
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
	}

	void ConfigureTypography()
	{
		ImGuiIO& io = ImGui::GetIO();
		constexpr float bodySize = 14.0f;
		constexpr const char* bodyPath = "C:/Windows/Fonts/segoeui.ttf";
		std::error_code error;
		if (std::filesystem::is_regular_file(bodyPath, error))
		{
			io.FontDefault = io.Fonts->AddFontFromFileTTF(bodyPath, bodySize);
		}
		if (!io.FontDefault)
		{
			io.FontDefault = io.Fonts->AddFontDefault();
		}

		const auto icons = Filesystem::GetExecutableDirectory() / "Fonts" / "fa-solid-900.ttf";
		if (std::filesystem::is_regular_file(icons, error))
		{
			static constexpr ImWchar iconRange[] = {0xf000, 0xf8ff, 0};
			ImFontConfig config;
			config.MergeMode = true;
			config.PixelSnapH = true;
			config.GlyphMinAdvanceX = bodySize;
			const std::string path = Strings::ToNarrow(icons.wstring());
			io.Fonts->AddFontFromFileTTF(path.c_str(), bodySize * 0.86f, &config, iconRange);
		}
	}
}
