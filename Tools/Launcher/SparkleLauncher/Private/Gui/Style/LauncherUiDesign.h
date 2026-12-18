#pragma once

#include <QtCore/QMargins>
#include <QtGui/QColor>

namespace SparkleLauncher::LauncherUi
{
	namespace Color
	{
		inline constexpr const char* Background = "#0f1110";
		inline constexpr const char* HeroBackground = "#030404";
		inline constexpr const char* Shell = "#151715";
		inline constexpr const char* Panel = "#1b1e1c";
		inline constexpr const char* PanelHover = "#242825";
		inline constexpr const char* Field = "#191c1a";
		inline constexpr const char* Border = "#222522";
		inline constexpr const char* BorderSoft = "#343934";
		inline constexpr const char* BorderStrong = "#454b45";
		inline constexpr const char* Divider = "#292d2a";
		inline constexpr const char* Accent = "#76b900";
		inline constexpr const char* AccentHover = "#8bd80f";
		inline constexpr const char* Selection = "#27351e";
		inline constexpr const char* TextPrimary = "#f4f6f3";
		inline constexpr const char* TextBody = "#d5d9d4";
		inline constexpr const char* TextSecondary = "#aeb5ac";
		inline constexpr const char* TextMuted = "#7e877d";
		inline constexpr const char* StateWarning = "#ffb454";

		QColor Hex(const char* value, int alpha = 255);
	}

	namespace Space
	{
		inline constexpr int XSmall = 4;
	}

	namespace Window
	{
		inline constexpr int MinimumWidth = 1280;
		inline constexpr int MinimumHeight = 720;
		inline constexpr int InitialWidth = 1480;
		inline constexpr int InitialHeight = 860;
	}

	namespace ContextSelector
	{
		inline constexpr int ComboHeight = 26;
	}

	namespace FooterContext
	{
		inline constexpr int FieldSpacing = 0;
		inline const QMargins Margins{18, 6, 18, 7};
		inline const QMargins FieldMargins{0, 0, 0, 0};
	}

	namespace Hero
	{
		inline constexpr int DesignWidth = 1560;
		inline constexpr int DesignHeight = 320;
		inline constexpr int CopyDividerX = 624;
		inline constexpr int MinimumHeight = 238;
		inline constexpr int MinimumWidth = 720;
		inline constexpr int CopyLeft = 56;
		inline constexpr int CopyTop = 48;
		inline constexpr int CopyBottom = 36;
		inline constexpr int CopyWidth = 450;
		inline constexpr int CopySpacing = 14;
		inline constexpr double MinimumCopyScale = 0.74;
		inline constexpr double MaximumCopyScale = 1.12;
	}

	namespace MapCatalog
	{
		inline constexpr int MinimumCardWidth = 400;
		inline constexpr int MaximumCardWidth = 620;
		inline constexpr int HorizontalSpacing = 14;
		inline constexpr int VerticalSpacing = 14;
		inline constexpr double CardAspectRatio = 2.42;
		inline const QMargins CardBodyMargins{14, 11, 14, 11};
	}
}
