// The icon-font glyphs the editor uses in labels, and the merge of that font into the default ImGui font.

#pragma once

#include <string>
#include <string_view>

namespace EditorGlyphs
{
	// Sparkle Editor Icons is the packaged subset of Font Awesome Free Solid 6.7.1.
	inline constexpr char Camera[] = "\xef\x80\xb0";
	inline constexpr char Clear[] = "\xef\x87\xb8";
	inline constexpr char Console[] = "\xef\x84\xa0";
	inline constexpr char DirectionalLight[] = "\xef\x86\x85";
	inline constexpr char EyeHidden[] = "\xef\x81\xb0";
	inline constexpr char EyeVisible[] = "\xef\x81\xae";
	inline constexpr char FolderOpen[] = "\xef\x81\xbc";
	inline constexpr char Level[] = "\xef\x89\xb9";
	inline constexpr char Light[] = "\xef\x83\xa7";
	inline constexpr char PointLight[] = "\xef\x86\x92";
	inline constexpr char RectLight[] = "\xef\x83\x88";
	inline constexpr char Reload[] = "\xef\x87\x80";
	inline constexpr char Reset[] = "\xef\x83\xa2";
	inline constexpr char Save[] = "\xef\x83\x87";
	inline constexpr char Search[] = "\xef\x80\x82";
	inline constexpr char Settings[] = "\xef\x80\x93";
	inline constexpr char Shader[] = "\xef\x8b\x9b";
	inline constexpr char SkinnedMesh[] = "\xef\x86\x83";
	inline constexpr char Sky[] = "\xef\x83\x82";
	inline constexpr char SpotLight[] = "\xef\x85\x80";
	inline constexpr char StaticMesh[] = "\xef\x86\xb2";
	inline constexpr char ViewAmbientOcclusion[] = "\xef\x81\x82";
	inline constexpr char ViewDiffuse[] = "\xef\x94\xbf";
	inline constexpr char ViewDirectDiffuse[] = "\xef\x83\xa7";
	inline constexpr char ViewDirectSpecular[] = "\xef\x8e\xa5";
	inline constexpr char ViewDirectSubsurface[] = "\xef\x97\x92";
	inline constexpr char ViewEmissive[] = "\xef\x81\xad";
	inline constexpr char ViewLit[] = "\xef\x86\x85";
	inline constexpr char ViewMetallic[] = "\xef\x81\xb6";
	inline constexpr char ViewMode[] = "\xef\x97\xbd";
	inline constexpr char ViewNormal[] = "\xef\x81\x87";
	inline constexpr char ViewRoughness[] = "\xef\x9b\xbc";
	inline constexpr char ViewSubsurfaceColor[] = "\xef\x81\x83";
	inline constexpr char ViewSubsurfaceStrength[] = "\xef\x9d\xb3";
	inline constexpr char WindowMaximize[] = "\xef\x8b\x90";
	inline constexpr char WindowRestore[] = "\xef\x8b\x92";

	// Font pixels are owned by the active ImGui atlas.
	void MergeIntoDefaultFont(float bodySizePixels);
	std::string Label(std::string_view glyph, std::string_view text);
}
