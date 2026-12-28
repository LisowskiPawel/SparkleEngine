// The Launcher's entry point: resolves the workspace it serves and shows the main window.

#include "Gui/LauncherMainWindow.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Workspace/Public/ToolOutputPaths.h"

#include <QtCore/QCommandLineParser>
#include <QtGui/QStyleHints>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>

static void ConfigureApplication(QApplication& application)
{
	application.setStyle("Fusion");
	application.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
	application.setApplicationName("Sparkle Launcher");
	application.setOrganizationName("Sparkle Engine");
}

static std::optional<std::filesystem::path> FindRequestedWorkspace(const QApplication& application)
{
	QCommandLineParser options;
	options.addHelpOption();
	options.addOption({"root", "Sparkle workspace directory containing .sparkle.", "PATH"});
	options.process(application);

	const auto rootPath = options.value("root").toStdWString();
	auto requestedWorkspace = Filesystem::FindWorkspaceRoot(rootPath);
	return requestedWorkspace;
}

int main(int argc, char** argv)
{
	QApplication application(argc, argv);
	ConfigureApplication(application);

	const std::optional<std::filesystem::path> workspace = FindRequestedWorkspace(application);
	const bool bHasWorkspace = static_cast<bool>(workspace);
	if (!bHasWorkspace)
	{
		QMessageBox::critical(nullptr, "Sparkle Launcher", "Open Launcher from a Sparkle workspace or pass --root <workspace-root>.");
		return 1;
	}

	SparkleTools::InitializeShowcasePaths(*workspace);
	LauncherMainWindow window(*workspace);
	window.show();
	const int resolvedMain = application.exec();
	return resolvedMain;
}
