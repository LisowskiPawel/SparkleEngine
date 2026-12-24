#include "Gui/LauncherMainWindow.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "ToolSupport/Public/ToolOutputPaths.h"

#include <QtCore/QCommandLineParser>
#include <QtGui/QStyleHints>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>

int main(int argc, char** argv)
{
	QApplication application(argc, argv);
	application.setStyle("Fusion");
	application.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
	application.setApplicationName("Sparkle Launcher");
	application.setOrganizationName("Sparkle Engine");

	QCommandLineParser options;
	options.addHelpOption();
	options.addOption({"root", "Sparkle workspace directory containing .sparkle.", "PATH"});
	options.process(application);
	const auto workspace = Filesystem::FindWorkspaceRoot(options.value("root").toStdWString());
	if (!workspace)
	{
		QMessageBox::critical(nullptr, "Sparkle Launcher", "Open Launcher from a Sparkle workspace or pass --root <workspace-root>.");
		return 1;
	}

	SparkleTools::InitializeShowcasePaths(*workspace);
	SparkleLauncher::LauncherMainWindow window(*workspace);
	window.show();
	return application.exec();
}
