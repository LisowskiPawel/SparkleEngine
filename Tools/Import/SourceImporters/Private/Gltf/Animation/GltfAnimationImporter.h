// Imports the one glTF animation a level requires, checked against the imported skeletons.

#pragma once

#include "SourceImporters/Public/SourceSceneImporter.h"

struct cgltf_data;

ImportedAnimationClip ImportGltfRequiredAnimation(const cgltf_data& data, const RequiredSourceAnimation& required, const ImportedScene& importedScene);
