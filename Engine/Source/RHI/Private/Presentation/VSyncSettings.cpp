// Vertical sync for swap chain presentation.

#include "Presentation/VSyncSettings.h"

ConsoleVariable<bool> CVarVSync("r.Rhi.Presentation.VSync", true, "Enable vertical sync during swap chain present.", ConsoleVariableScope::UserSetting);
