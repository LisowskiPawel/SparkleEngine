// Bakes an imported animation channel into the keys preview playback evaluates.

#include "SceneCookStages.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cmath>

std::size_t BakeAnimationPreviewTrack(const ImportedAnimationChannel& channel, float durationSeconds, ozz::animation::offline::RawAnimation::JointTrack& track)
{
	const float inverseDuration = 1.0f / (durationSeconds > 0.0f ? durationSeconds : 1.0f);
	const bool bFiniteInverseDuration = std::isfinite(inverseDuration);
	if (!bFiniteInverseDuration)
	{
		throw Diagnostics::Error("Animation preview duration is too small for normalized sampling; rebake the clip.");
	}

	float previousRatio = -1.0f;
	for (const auto& key : channel.Keyframes)
	{
		const float time = key.TimeSeconds;
		const auto& components = key.Value;

		const float ratio = time * inverseDuration;
		const bool bCollapsedStart = time > 0.0f && ratio <= 0.0f;
		const bool bCollapsedEnd = time < durationSeconds && ratio >= 1.0f;
		const bool bInvalidRatio = ratio <= previousRatio || bCollapsedStart;
		const bool bInvalidInterval = bInvalidRatio || bCollapsedEnd;
		if (bInvalidInterval)
		{
			throw Diagnostics::Error("Animation preview time normalization merges samples or loses a clip boundary; shorten or rebake the clip.");
		}

		for (float component : {components.x, components.y, components.z, components.w})
		{
			const bool bInvalidComponent = !std::isfinite(component) || std::abs(component) > 65504.0f;
			if (bInvalidComponent)
			{
				throw Diagnostics::Error("Animation preview contains non-finite or out-of-range skeletal values; rescale or bake the source asset.");
			}
		}

		const bool bIsRotation = channel.TargetPath == ImportedAnimationTargetPath::Rotation;
		if (bIsRotation)
		{
			track.rotations.push_back({time, {components.x, components.y, components.z, components.w}});
		}
		else
		{
			const bool bIsTranslation = channel.TargetPath == ImportedAnimationTargetPath::Translation;
			if (bIsTranslation)
			{
				track.translations.push_back({time, {components.x, components.y, components.z}});
			}
			else
			{
				track.scales.push_back({time, {components.x, components.y, components.z}});
			}
		}

		previousRatio = ratio;
	}

	const std::size_t bakeAnimationPreviewTrack = channel.Keyframes.size();
	return bakeAnimationPreviewTrack;
}
