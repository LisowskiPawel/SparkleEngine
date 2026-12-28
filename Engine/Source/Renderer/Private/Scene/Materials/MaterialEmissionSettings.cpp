// Console variables that control whether materials emit light.

#include "Scene/Materials/MaterialEmissionSettings.h"

ConsoleVariable<bool> CVarEmissiveEnabled("r.Lighting.Emissive", true, "Evaluate visible material emission and emissive lighting.");
