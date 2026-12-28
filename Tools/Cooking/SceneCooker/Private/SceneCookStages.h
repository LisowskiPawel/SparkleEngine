// The stages that build the skeleton and animation assets of a cooked scene.

#pragma once

#include "SceneCooker/Public/SceneCooker.h"

#include <ozz/animation/offline/raw_animation.h>

void BuildCookedSkeletons(const ImportedScene& importedScene, std::string_view sourceId, CookedSceneBuild& outBuild);
void BuildCookedAnimations(const ImportedScene& importedScene, std::string_view sourceId, CookedSceneBuild& outBuild);

// Returns the number of keys written to the track.
std::size_t BakeAnimationPreviewTrack(const ImportedAnimationChannel& channel, float durationSeconds, ozz::animation::offline::RawAnimation::JointTrack& track);
