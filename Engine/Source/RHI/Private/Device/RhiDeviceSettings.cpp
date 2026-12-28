// Settings that influence which GPU the engine runs on.

#include "Device/RhiDeviceSettings.h"

ConsoleVariable<bool> CVarPreferHighPerformanceAdapter("r.PreferHighPerformanceAdapter", true, "Prefer the high-performance GPU when selecting an adapter.", ConsoleVariableScope::UserSetting);
