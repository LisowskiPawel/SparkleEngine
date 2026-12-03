#pragma once

#include <functional>

class QVBoxLayout;
class QWidget;

namespace SparkleLauncher
{
	class LauncherSettings;
	void BuildLauncherCleanOptions(QVBoxLayout& layout, LauncherSettings& settings, const std::function<void(QWidget*)>& registerFocusable, const std::function<void()>& selectionChanged);
}
