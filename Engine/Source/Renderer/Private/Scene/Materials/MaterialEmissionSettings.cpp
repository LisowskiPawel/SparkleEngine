// Console variables that control whether materials emit light.

#include "Scene/Materials/MaterialEmissionSettings.h"

ConsoleVariable<bool> CVarEmissiveEnabled("r.Lighting.Emissive", true, "Evaluate material emission on visible surfaces and ray hits.");
