#pragma once

#include "Gui/Widgets/LauncherSelectionWidgets.h"
#include <string_view>

namespace SparkleLauncher
{
	QVector<LauncherSelectionOption> BuildExternalCaptureOptions(std::string_view api, std::string_view profile);
}
