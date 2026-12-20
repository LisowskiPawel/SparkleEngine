#include "Gui/Shell/LauncherMainWindow.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolMain.h"
#include "ToolOutputPaths.h"

#include <QtGui/QStyleHints>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>

namespace SparkleLauncher
{
	static int RunLauncher(int argc, char** argv)
	{
		std::filesystem::path requested;
		for (int index = 1; index + 1 < argc; ++index)
		{
			if (std::string_view(argv[index]) == "--root")
			{
				requested = Strings::ToWide(argv[index + 1]);
				break;
			}
		}

		QApplication application(argc, argv);
		application.setStyle("Fusion");
		application.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
		application.setApplicationName("Sparkle Launcher");
		application.setOrganizationName("Sparkle Engine");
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

int main()
{
	return SparkleTools::RunToolMain(SparkleLauncher::RunLauncher);
}
