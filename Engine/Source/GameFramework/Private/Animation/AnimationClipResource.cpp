// One animation clip ready for playback, bound to the skeleton it animates.

#include "Animation/AnimationClipResource.h"

#include "Animation/OzzArchive.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Core/Public/Diagnostics/Error.h"

#include <ozz/base/io/archive.h>

#include <algorithm>

AnimationClipResource LoadAnimationClip(std::span<const std::uint8_t> bytes, std::span<const SkeletonResource> skeletons)
{
	const Assets::AnimationAsset asset = Assets::ReadAnimation(bytes);
	const auto skeleton = std::ranges::find(skeletons, asset.targetSkeletonAssetId, &SkeletonResource::assetId);
	if (skeleton == skeletons.end())
	{
		throw Diagnostics::Error("The skeleton this animation targets was not loaded with the scene.");
	}

	ozz::io::MemoryStream stream;
	FillOzzStream(stream, asset.ozzArchive);
	ozz::io::IArchive archive(&stream);

	const auto skeletonIndex = static_cast<std::size_t>(skeleton - skeletons.begin());
	AnimationClipResource clip{.skeletonIndex = skeletonIndex, .durationSeconds = asset.durationSeconds};
	const bool bAnimation = archive.TestTag<ozz::animation::Animation>();
	if (bAnimation)
	{
		archive >> clip.animation;
	}

	// Ozz leaves the animation empty when the archive is of a version it cannot read.
	if (clip.animation.num_tracks() != skeleton->evaluation.num_joints())
	{
		throw Diagnostics::Error("The animation does not fit its skeleton; recook the asset.");
	}
	return clip;
}
