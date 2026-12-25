// Builds Ozz animations from the imported animation clips of one scene.

#include "Animation/CookedAnimationAssetBuilder.h"
#include "Animation/AnimationPreviewBaker.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/FnvHash.h"

#include <ozz/animation/offline/animation_builder.h>
#include <ozz/animation/runtime/skeleton_utils.h>

#include <format>
#include <utility>

namespace CookedAnimationAssetBuilder
{
	static void FillRestPoseTracks(const ozz::animation::Skeleton& skeleton, ozz::animation::offline::RawAnimation& raw)
	{
		for (int joint = 0; joint < skeleton.num_joints(); ++joint)
		{
			const auto rest = ozz::animation::GetJointRestPoseLocalSpace(skeleton, joint);
			auto& track = raw.tracks[joint];
			if (track.translations.empty())
			{
				track.translations.push_back({0.0f, rest.translation});
			}
			if (track.rotations.empty())
			{
				track.rotations.push_back({0.0f, rest.rotation});
			}
			if (track.scales.empty())
			{
				track.scales.push_back({0.0f, rest.scale});
			}
		}
	}

	static ozz::animation::Animation PrepareAnimation(const ImportedAnimationClip& clip, const CookedSkeletonAssetBuild& skeleton)
	{
		ozz::animation::offline::RawAnimation raw;
		raw.name.assign(clip.name.data(), clip.name.size());
		raw.duration = clip.durationSeconds > 0.0f ? clip.durationSeconds : 1.0f;
		raw.tracks.resize(skeleton.evaluation.num_joints());

		std::size_t keyCount = 0;
		for (const auto& channel : clip.channels)
		{
			const auto& joint = skeleton.joints[channel.targetJointIndex];
			auto& track = raw.tracks[joint.evaluationJointIndex];
			keyCount += AnimationPreviewBaker::BakeTrack(channel, clip.durationSeconds, track);
			if (keyCount > Assets::kMaxAnimationKeys)
			{
				throw Diagnostics::Error("Animation preview exceeds the supported key capacity.");
			}
		}

		FillRestPoseTracks(skeleton.evaluation, raw);
		ozz::animation::offline::AnimationBuilder builder;
		auto animation = builder(raw);
		if (!animation)
		{
			throw Diagnostics::Error("Could not prepare the animation preview.");
		}
		return std::move(*animation);
	}

	static CookedAnimationAssetBuild BuildAsset(std::string_view sceneAssetId, const ImportedAnimationClip& importedClip, const CookedSceneBuild& build)
	{
		const bool bValidName = importedClip.name.size() < 64 && importedClip.name.find('\0') == std::string::npos;
		if (!bValidName)
		{
			throw Diagnostics::Error(std::format("Imported animation clip {} exceeds the cooked name limit.", importedClip.sourceAnimationIndex));
		}
		const auto& skeleton = build.skeletonAssets[importedClip.targetSkeletonIndex];
		return {
			.assetId = Hash::Fnv1a64(std::format("{}#animation#{}", sceneAssetId, importedClip.sourceAnimationIndex)),
			.targetSkeletonAssetId = skeleton.assetId,
			.durationSeconds = importedClip.durationSeconds,
			.animation = PrepareAnimation(importedClip, skeleton)
		};
	}

	void Build(const ImportedScene& importedScene, std::string_view sceneAssetId, CookedSceneBuild& outBuild)
	{
		if (importedScene.animation)
		{
			const auto& asset = outBuild.animationAssets.emplace_back(BuildAsset(sceneAssetId, *importedScene.animation, outBuild));
			outBuild.scene.animationReferences.push_back({.animationAssetId = asset.assetId, .sourceInstanceId = outBuild.sourceInstanceId});
		}
	}
}
