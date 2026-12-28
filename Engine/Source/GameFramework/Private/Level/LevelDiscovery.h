// Finds the levels a project offers.

#pragma once

#include "GameFramework/Public/Level/LevelSession.h"

// Reads every valid level document of the project and adds the built-in level "Empty".
LevelSession::LevelsByName DiscoverProjectLevels();
