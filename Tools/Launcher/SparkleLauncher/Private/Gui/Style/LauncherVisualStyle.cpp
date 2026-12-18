#include "Gui/Style/LauncherVisualStyle.h"

#include "Gui/Style/LauncherUiDesign.h"

#include <QtCore/QString>
#include <QtWidgets/QWidget>

#ifdef Q_OS_WIN
  #ifndef NOMINMAX
	#define NOMINMAX
  #endif
  #include <windows.h>
#endif

namespace SparkleLauncher
{

	static void AddStyleRule(QString& style, const QString& selector, const QString& body)
	{
		style += selector + " { " + body + " }";
	}

	static QString UiColor(const char* color)
	{
		return QString::fromLatin1(color);
	}

	void ApplyLauncherVisualStyle(QWidget& rootWidget)
	{
		const QString background = UiColor(LauncherUi::Color::Background);
		const QString shell = UiColor(LauncherUi::Color::Shell);
		const QString panelHover = UiColor(LauncherUi::Color::PanelHover);
		const QString field = UiColor(LauncherUi::Color::Field);
		const QString border = UiColor(LauncherUi::Color::Border);
		const QString borderSoft = UiColor(LauncherUi::Color::BorderSoft);
		const QString borderStrong = UiColor(LauncherUi::Color::BorderStrong);
		const QString divider = UiColor(LauncherUi::Color::Divider);
		const QString accent = UiColor(LauncherUi::Color::Accent);
		const QString accentHover = UiColor(LauncherUi::Color::AccentHover);
		const QString& focus = accent;
		const QString& primary = accent;
		const QString& primaryHover = accentHover;
		const QString selection = UiColor(LauncherUi::Color::Selection);
		const QString textPrimary = UiColor(LauncherUi::Color::TextPrimary);
		const QString textBody = UiColor(LauncherUi::Color::TextBody);
		const QString textSecondary = UiColor(LauncherUi::Color::TextSecondary);
		const QString textMuted = UiColor(LauncherUi::Color::TextMuted);

		QString style;

		const auto addRule = [&style](const QString& selector, const QString& body)
		{
			AddStyleRule(style, selector, body);
		};

		addRule("QMainWindow, QWidget", "background: " + background + "; color: " + textBody + "; font-family: 'Segoe UI Variable', 'Segoe UI'; font-size: 9.5pt;");
		addRule("QLabel", "color: " + textBody + "; background: transparent;");
		addRule("#FooterContextPanel", "background: #181b19; border: none; border-top: 1px solid " + divider + ";");

		addRule("#FooterContextItem", "background: transparent; border: none;");
		addRule("#FooterContextItem QCheckBox, #FooterContextItem QToolButton", "background: transparent;");
		addRule("#FooterContextItem QToolButton", "padding: 0; border: 1px solid transparent; border-radius: 2px;");
		addRule("#FooterContextItem QToolButton:hover", "background: " + panelHover + ";");
		addRule("#FooterContextItem QToolButton:focus", "border-color: " + focus + ";");
		addRule("#FooterContextDivider", "background: #363b37; border: none;");
		addRule("#FooterFieldLabel", "color: " + textMuted + "; font-size: 8pt; font-weight: 650; padding: 0 4px;");

		addRule(
		    "#FooterContextCombo",
		    "background: transparent; border: 1px solid transparent; border-radius: 3px; padding: 1px 22px 1px 3px; color: " + textPrimary
		        + "; min-height: 24px; max-height: 26px; font-size: 9pt; font-weight: 700;");

		addRule("#FooterContextCombo:hover", "background: #242825; border-color: #414741;");
		addRule("#FooterContextCombo:focus, #FooterContextCombo:on", "background: #222820; border-color: " + focus + ";");
		addRule("#FooterContextCombo:disabled", "background: transparent; border-color: transparent; color: " + textMuted + ";");
		addRule("#FooterContextCombo::drop-down", "border: none; width: 18px;");
		addRule("#FooterContextCombo::down-arrow", "image: url(:/SparkleLauncher/footer-chevron.xpm); width: 7px; height: 4px; margin-right: 4px;");
		addRule("#OptionsScrollArea, #OptionsContent", "background: transparent; border: none;");
		addRule("#OptionsScrollArea QWidget", "background: transparent;");
		addRule("#SceneCatalog", "background: transparent; border: none; margin-top: 4px;");
		addRule("#CommandHeroCard", "background: transparent; border: none; border-radius: 0;");
		addRule("#CommandHeroTitle", "color: #ffffff; font-size: 24pt; font-weight: 700; letter-spacing: -0.35px;");
		addRule("#CommandHeroText", "color: " + textBody + "; font-size: 10.25pt; line-height: 140%;");

		addRule(
		    "QPushButton#CommandSecondaryButton",
		    "background: #2b2f2a; color: " + textBody + "; border: 1px solid " + borderSoft
		        + "; border-top-color: #42493f; border-radius: 3px; padding: 6px 13px; font-weight: 750; min-width: 142px;");

		addRule("QPushButton#CommandSecondaryButton:hover", "background: " + panelHover + "; color: " + textPrimary + ";");
		addRule("QPushButton#CommandSecondaryButton:disabled", "background: #252923; color: " + textMuted + "; border: 1px solid #343a33;");
		addRule("#SceneCatalogTitle", "color: " + textPrimary + "; font-size: 13.5pt; font-weight: 700; padding: 0 0 3px 0;");
		addRule("#MapCardSourceButton", "background: transparent; color: " + textSecondary + "; border: 1px solid #4b524d; border-radius: 4px; padding: 2px 8px; font-size: 8.25pt; font-weight: 650;");
		addRule("#MapCardSourceButton:hover", "background: #32373a; color: #ffffff; border-color: #707a75;");
		addRule("#MapCardActionButton", "background: #26321f; color: #f4f7f1; border: 1px solid " + accent + "; border-radius: 4px; padding: 2px 8px; font-size: 8.25pt; font-weight: 700;");
		addRule("#MapCardActionButton:hover", "background: " + accent + "; color: #071006; border-color: #a8ed4f;");
		addRule("#MapCardActionButton:disabled", "background: #2d312d; color: " + textMuted + "; border-color: #41483e;");
		addRule("#MutedLabel", "color: " + textMuted + "; padding: 4px 0;");

		addRule("QPushButton", "background: " + primary + "; color: #071006; border: 1px solid #92d83a; border-radius: 4px; padding: 6px 15px; font-weight: 700;");
		addRule("QPushButton:hover", "background: " + primaryHover + ";");
		addRule("QPushButton:focus, QToolButton:focus", "border: 1px solid " + focus + ";");
		addRule("QPushButton:disabled", "background: #2d312d; border: 1px solid " + border + "; border-top-color: #41483e; color: " + textMuted + ";");
		addRule("#SecondaryButton", "background: #2a2d2a; color: " + textBody + "; border: 1px solid " + borderSoft + "; border-radius: 4px; padding: 0 10px; font-size: 8.5pt; font-weight: 650;");

		addRule(
		    "QComboBox, QLineEdit",
		    "background: " + field + "; border: 1px solid " + borderStrong + "; border-radius: 4px; padding: 5px 9px; color: " + textBody + "; selection-background-color: " + selection
		        + "; min-height: 26px;");

		addRule("QComboBox:focus, QLineEdit:focus", "border: 1px solid " + focus + ";");
		addRule("QComboBox:disabled", "background: " + shell + "; border: 1px solid " + border + "; color: " + textMuted + ";");
		addRule("QCheckBox", "spacing: 8px; padding: 0; color: " + textBody + "; font-size: 9pt;");
		addRule("QCheckBox::indicator", "width: 14px; height: 14px; border-radius: 3px;");
		addRule("QCheckBox::indicator:unchecked", "background: #151715; border: 1px solid #596056;");
		addRule("QCheckBox::indicator:unchecked:hover", "border: 1px solid " + accent + ";");
		addRule("QCheckBox::indicator:checked", "background: " + accent + "; border: 1px solid #9bdd42;");
		addRule("QCheckBox::indicator:disabled", "background: #242724; border: 1px solid #3a3f39;");
		addRule("QCheckBox:focus", "border: 1px solid " + focus + "; border-radius: 2px; color: " + textPrimary + ";");
		addRule("QCheckBox:disabled", "color: " + textMuted + ";");
		addRule("QScrollBar:vertical", "background: transparent; width: 10px; margin: 2px 1px;");
		addRule("QScrollBar::handle:vertical", "background: #434b42; border-radius: 4px; min-height: 44px;");
		addRule("QScrollBar::handle:vertical:hover", "background: #626d5f;");
		addRule("QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical", "height: 0; background: transparent;");
		addRule("QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical", "background: transparent;");

		rootWidget.setStyleSheet(style);
	}

	void ApplyNativeDarkTitleBar(QWidget& window)
	{
#ifdef Q_OS_WIN
		using DwmSetWindowAttributeFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
		HMODULE dwmapi = LoadLibraryW(L"dwmapi.dll");
		if (dwmapi == nullptr)
		{
			return;
		}

		auto setWindowAttribute = reinterpret_cast<DwmSetWindowAttributeFn>(GetProcAddress(dwmapi, "DwmSetWindowAttribute"));
		if (setWindowAttribute == nullptr)
		{
			FreeLibrary(dwmapi);
			return;
		}

		HWND hwnd = reinterpret_cast<HWND>(window.winId());
		BOOL darkMode = TRUE;
		constexpr DWORD kDwmUseImmersiveDarkMode = 20;
		constexpr DWORD kDwmUseImmersiveDarkModeLegacy = 19;
		HRESULT result = setWindowAttribute(hwnd, kDwmUseImmersiveDarkMode, &darkMode, sizeof(darkMode));
		if (FAILED(result))
		{
			setWindowAttribute(hwnd, kDwmUseImmersiveDarkModeLegacy, &darkMode, sizeof(darkMode));
		}

		constexpr DWORD kDwmCaptionColor = 35;
		constexpr DWORD kDwmTextColor = 36;
		const COLORREF captionColor = RGB(17, 19, 18);
		const COLORREF textColor = RGB(242, 244, 241);
		setWindowAttribute(hwnd, kDwmCaptionColor, &captionColor, sizeof(captionColor));
		setWindowAttribute(hwnd, kDwmTextColor, &textColor, sizeof(textColor));
		FreeLibrary(dwmapi);
#else
		Q_UNUSED(window);
#endif
	}
}
