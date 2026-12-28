// Finds the levels a project offers.

#pragma once

#include "GameFramework/Public/Level/LevelSession.h"

#include <filesystem>

// Reads every valid level document of the project and adds the built-in level "Empty".
LevelSession::LevelsByName DiscoverLevels(const std::filesystem::path& projectRoot);
