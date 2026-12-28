// Console variables that control how visible mesh instances are batched for drawing.

#include "View/MeshInstanceBatchSettings.h"

ConsoleVariable<bool> CVarRendererMeshAutoBatching("r.Scene.Meshes.AutoBatching", true, "Build renderer-side auto batches for compatible flat mesh instances.", ConsoleVariableScope::UserSetting);
