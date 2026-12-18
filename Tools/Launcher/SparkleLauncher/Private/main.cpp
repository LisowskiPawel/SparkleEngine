#include "Gui/Shell/LauncherMainWindow.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "ToolMain.h"
#include "ToolOutputPaths.h"

#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>

namespace SparkleLauncher
{
	static int RunLauncher(int argc, char** argv)
	{
		QApplication application(argc, argv);
		application.setApplicationName("Sparkle Launcher");
		application.setOrganizationName("Sparkle Engine");

		std::filesystem::path requested;
		const auto arguments = application.arguments();
		const int rootOption = arguments.indexOf("--root");
		if (rootOption >= 0 && rootOption + 1 < arguments.size())
		{
			requested = arguments[rootOption + 1].toStdWString();
		}
		const auto workspace = Filesystem::FindWorkspaceRoot(requested);
		if (!workspace)
		{
			QMessageBox::critical(nullptr, "Sparkle Launcher", "Open Launcher from a Sparkle workspace or pass --root <workspace-root>.");
			return 1;
		}

		SparkleTools::InitializeShowcasePaths(*workspace);
		LauncherMainWindow window(*workspace);
		window.show();
		return application.exec();
	}
}

int main(int argc, char** argv)
{
	return SparkleTools::RunToolMain(argc, argv, SparkleLauncher::RunLauncher);
}
