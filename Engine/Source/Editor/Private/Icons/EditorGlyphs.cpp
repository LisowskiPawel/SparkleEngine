// The icon symbols the editor places beside the text of its menus, buttons and lists.

#include "Icons/EditorGlyphs.h"

#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Strings/StringUtils.h"

#include <filesystem>
#include <format>
#include <imgui.h>

namespace EditorGlyphs
{
	void MergeIntoDefaultFont(float bodySizePixels)
	{
		const std::filesystem::path iconFont = Filesystem::GetExecutableDirectory() / "Fonts" / "SparkleEditorIcons.ttf";
		std::error_code fileError;
		const bool bIsRegularFile = std::filesystem::is_regular_file(iconFont, fileError);
		if (bIsRegularFile)
		{
			ImFontConfig config;
			config.MergeMode = true;
			config.PixelSnapH = true;
			config.GlyphMinAdvanceX = bodySizePixels;

			const auto iconFontText = iconFont.wstring();
			const std::string path = Strings::ToNarrow(iconFontText);
			ImGui::GetIO().Fonts->AddFontFromFileTTF(path.c_str(), bodySizePixels * 0.86f, &config);
		}
	}

	std::string Label(std::string_view glyph, std::string_view text)
	{
		auto label = std::format("{} {}", glyph, text);
		return label;
	}
}
