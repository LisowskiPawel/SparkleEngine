// Settings that influence which GPU the engine runs on.

#include "Device/RhiDeviceSettings.h"

ConsoleVariable<bool> CVarPreferHighPerformanceAdapter(
	"r.Rhi.Device.PreferHighPerformanceAdapter",
	true,
	"Prefer the high-performance GPU when selecting an adapter.",
	ConsoleVariableScope::UserSetting);
