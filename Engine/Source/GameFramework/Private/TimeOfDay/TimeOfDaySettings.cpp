// The solar hour used to light the level.

#include "TimeOfDay/TimeOfDaySettings.h"

ConsoleVariable<float> CVarTimeOfDay("r.World.TimeOfDay.SolarHour", 17.0f, "Solar hour that lights the level, from 0 to 24.", ConsoleVariableScope::UserSetting);
