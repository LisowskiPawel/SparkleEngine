#pragma once

#include <filesystem>

class QFrame;
class QWidget;

namespace SparkleLauncher
{
	QFrame* CreateSceneHeroCard(const std::filesystem::path& workspaceRoot, QWidget* parent);
}
