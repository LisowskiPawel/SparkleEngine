// Console variables that control how the ray tracing scene's acceleration structures are built.

#include "Scene/RayTracing/RayTracingSceneSettings.h"

ConsoleVariable<bool> CVarRayTracingTlasRefit("r.Scene.RayTracing.Tlas.Refit", true, "Use TLAS refit/update after the initial full build.", ConsoleVariableScope::UserSetting);
