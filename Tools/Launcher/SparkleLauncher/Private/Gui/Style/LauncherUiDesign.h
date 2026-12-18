#pragma once

#include <QtCore/QMargins>
#include <QtCore/QSize>
#include <QtCore/QtGlobal>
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
		inline constexpr const char* StateQueued = "#8b949e";
		inline constexpr const char* StateRunning = Accent;
		inline constexpr const char* StateSuccess = "#7ee787";
		inline constexpr const char* StateDestructive = "#ff7b72";
		inline constexpr const char* StateWarning = "#ffb454";

		QColor Hex(const char* value, int alpha = 255);
	}

	namespace Space
	{
		inline constexpr int XSmall = 4;
		inline constexpr int Small = 8;
		inline constexpr int Medium = 12;
	}

	namespace Window
	{
		inline constexpr int MinimumWidth = 1280;
		inline constexpr int MinimumHeight = 720;
		inline constexpr int InitialWidth = 1480;
		inline constexpr int InitialHeight = 860;
	}

	namespace Icon
	{
		inline constexpr int DefaultSize = 14;
	}

	namespace ContextSelector
	{
		inline constexpr int ComboHeight = 26;
		inline constexpr int RunModeComboMinWidth = 86;
		inline constexpr int RunModeComboMaxWidth = 110;
		inline constexpr int ConfigurationComboMinWidth = 140;
		inline constexpr int ConfigurationComboMaxWidth = 180;
		inline constexpr int CaptureComboWidth = 136;
		inline constexpr int GraphicsApiComboMinWidth = 92;
		inline constexpr int GraphicsApiComboMaxWidth = 116;
	}

	namespace FooterContext
	{
		inline constexpr int ItemSpacing = 10;
		inline constexpr int FieldSpacing = 0;
		inline constexpr int DividerHeight = 32;
		inline const QMargins Margins{18, 6, 18, 7};
		inline const QMargins FieldMargins{0, 0, 0, 0};
	}

	namespace Selector
	{
		inline constexpr int PopupHorizontalPadding = 36;
		inline constexpr int PopupMaxWidth = 440;
	}

	namespace Row
	{
		inline constexpr int StatusActionWidth = 88;
		inline constexpr int StatusActionHeight = 28;
	}

	namespace Page
	{
		inline constexpr int BottomMargin = 32;
	}

	namespace TextEdit
	{
		inline constexpr int MinHeight = 78;
		inline constexpr int MaxHeight = 118;
	}

	namespace OperationOutput
	{
		inline constexpr int MinHeight = 96;
		inline constexpr int CompactMaxHeight = 128;
		inline constexpr int ProminentMinHeight = 136;
		inline constexpr int MaxHeight = 220;
	}

	namespace Activity
	{
		inline constexpr int CollapsedHeight = 40;
		inline constexpr int ExpandedHeight = 260;
		inline constexpr int ListWidth = 280;
		inline constexpr int RowHeight = 34;
		inline constexpr const char* ExpandGlyph = "Show";
		inline constexpr const char* CollapseGlyph = "Hide";

		inline const QSize ToggleButtonSize{50, 24};
		inline const QMargins HeaderMargins{18, 7, 18, 7};
		inline const QMargins RailMargins{4, 4, 4, 4};
		inline const QMargins OutputMargins{6, 4, 6, 6};
	}

	namespace Section
	{
		inline constexpr int Spacing = 4;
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

	namespace Scenes
	{
		inline constexpr int ReloadButtonHeight = 36;
		inline constexpr int CatalogSpacing = 4;
		inline const QMargins CatalogMargins{0, 6, 0, 6};

		inline constexpr int BodyLeft = 36;
		inline constexpr int BodyTop = 26;
		inline constexpr int BodyRight = 36;
		inline constexpr int BodyBottom = 0;
		inline constexpr int SectionSpacing = 10;
	}

	namespace MapCatalog
	{
		inline constexpr int MinimumCardWidth = 400;
		inline constexpr int MaximumCardWidth = 620;
		inline constexpr int MaximumColumns = 4;
		inline constexpr int HorizontalSpacing = 14;
		inline constexpr int VerticalSpacing = 14;
		inline constexpr double CardAspectRatio = 2.42;
		inline const QMargins CardBodyMargins{14, 11, 14, 11};
	}
}
