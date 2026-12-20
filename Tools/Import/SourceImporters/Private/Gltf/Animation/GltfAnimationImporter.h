#pragma once

#include "SourceSceneImporter.h"

struct cgltf_data;

namespace GltfAnimationImporter
{
	ImportedAnimationClip ImportRequiredAnimation(const cgltf_data& data, const RequiredSourceAnimation& required, const ImportedScene& importedScene);
}
