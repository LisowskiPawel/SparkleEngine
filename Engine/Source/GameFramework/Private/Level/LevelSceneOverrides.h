// Keeps what a level stores about its scene objects consistent with the scene asset.

#pragma once

#include "GameFramework/Public/Rendering/MaterialHandle.h"

struct LevelDesc;
struct LevelObjectOverride;
struct SceneDesc;

MaterialHandle ResolveSceneObjectMaterial(const SceneDesc& scene, const LevelObjectOverride& object);

// Drops the overrides that match the scene asset, so the document stores only what the level changed.
void KeepChangedSceneObjects(LevelDesc& level, const SceneDesc& scene);
