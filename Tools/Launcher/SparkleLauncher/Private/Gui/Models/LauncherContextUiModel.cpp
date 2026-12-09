#include "Gui/Models/LauncherContextUiModel.h"

#include "SparkleLauncher/BuildProfileCatalog.h"

#include <QtCore/QStringList>

#include <algorithm>
#include <string>

namespace SparkleLauncher
{
	static QVector<LauncherSelectionOption> BuildRunModeOptions()
	{
		return {
		    {"Editor", "editor", "Open the selected map in the project editor.", true},
		    {"Game", "game", "Run the selected map in the standalone game.", true},
		};
	}

	static QVector<LauncherSelectionOption> BuildGraphicsApiOptions()
	{
		return {
		    {"D3D12", "d3d12", "Device support is checked when the product starts.", true},
		    {"Vulkan", "vulkan", "Device support is checked when the product starts.", true},
		};
	}

	static QVector<LauncherSelectionOption> BuildConfigurationOptions()
	{
		const auto& profiles = GetBuildProfileCatalog();
		QVector<LauncherSelectionOption> options;
		for (const BuildProfile& profile : profiles)
		{
			const QString displayName = QString::fromStdString(ToString(profile.State));
			const QString value = displayName.toLower();
			const auto existing = std::ranges::find(options, value, &LauncherSelectionOption::Value);
			if (existing != options.end())
			{
				continue;
			}

			const auto hasProfile = [&profiles, &profile](BuildProfileTarget target)
			{
				return std::ranges::any_of(profiles, [&profile, target](const BuildProfile& candidate) { return candidate.State == profile.State && candidate.Target == target; });
			};

			QStringList missingProfiles;
			if (!hasProfile(BuildProfileTarget::Editor))
			{
				missingProfiles.push_back("editor");
			}
			if (!hasProfile(BuildProfileTarget::Game))
			{
				missingProfiles.push_back("game");
			}
			const bool bAvailable = missingProfiles.empty();
			options.push_back(
			    {displayName,
			        value,
			        bAvailable ? QStringLiteral("Editor and game profiles can be prepared automatically.") : QStringLiteral("Missing %1 build profile support.").arg(missingProfiles.join(" and ")),
			        bAvailable});
		}
		return options;
	}

	LauncherContextUiModel LauncherContextUiModel::Build()
	{

		return {
		    .RunModes = BuildRunModeOptions(),
		    .GraphicsApis = BuildGraphicsApiOptions(),
		    .BuildConfigurations = BuildConfigurationOptions(),
		};
	}
}
