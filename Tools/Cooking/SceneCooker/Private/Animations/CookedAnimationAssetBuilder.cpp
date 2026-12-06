#include "PCH.h"

#include "Animations/CookedAnimationAssetBuilder.h"
#include "Animations/AnimationPreviewBaker.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/HashUtils.h"

#include <ozz/animation/offline/animation_builder.h>
#include <ozz/animation/runtime/skeleton_utils.h>

#include <cmath>
#include <format>
#include <string>
#include <unordered_set>
#include <utility>

namespace CookedAnimationAssetBuilder
{
	static Assets::CookedAssetId BuildAnimationAssetId(std::string_view sceneAssetId, std::uint32_t sourceAnimationIndex)
	{
		return Hash::Fnv1a64(std::string(sceneAssetId) + "#animation#" + std::to_string(sourceAnimationIndex));
	}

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
			if (channel.samplerIndex >= clip.samplers.size() || channel.targetJointIndex >= skeleton.joints.size())
			{
				throw Diagnostics::Error("Imported animation references an invalid sampler or skin joint.");
			}
			const auto& joint = skeleton.joints[channel.targetJointIndex];
			auto& track = raw.tracks[joint.evaluationJointIndex];
			const bool bUnboundTranslation = channel.targetPath == ImportedAnimationTargetPath::Translation && track.translations.empty();
			const bool bUnboundRotation = channel.targetPath == ImportedAnimationTargetPath::Rotation && track.rotations.empty();
			const bool bUnboundScale = channel.targetPath == ImportedAnimationTargetPath::Scale && track.scales.empty();
			if (channel.targetNodeIndex != joint.sourceNodeIndex || !(bUnboundTranslation || bUnboundRotation || bUnboundScale))
			{
				throw Diagnostics::Error("Imported animation has an invalid or duplicate joint channel.");
			}
			keyCount += AnimationPreviewBaker::BakeTrack(clip.samplers[channel.samplerIndex], channel.targetPath, clip.durationSeconds, track);
			if (keyCount > Assets::kMaxCookedAnimationKeys)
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

	static CookedAnimationAssetBuild BuildAsset(std::string_view sceneAssetId, const ImportedAnimationClip& importedClip, std::size_t clipIndex, const CookedSceneBuild& build)
	{
		const bool bValidName = importedClip.name.size() < 64 && importedClip.name.find('\0') == std::string::npos;
		const bool bValidClip = importedClip.IsValid() && std::isfinite(importedClip.durationSeconds);
		const bool bTargetSkeletonPresent = importedClip.targetSkeletonIndex < build.outputs.skeletonAssets.size();
		if (!bValidClip || !bValidName || !bTargetSkeletonPresent)
		{
			throw Diagnostics::Error(std::format("Imported animation clip {} is invalid.", clipIndex));
		}

		const auto& skeleton = build.outputs.skeletonAssets[importedClip.targetSkeletonIndex];
		if (skeleton.assetId == Assets::InvalidCookedAssetId)
		{
			throw Diagnostics::Error(std::format("Imported animation clip {} has no target skeleton.", clipIndex));
		}
		return {
		    .assetId = BuildAnimationAssetId(sceneAssetId, importedClip.sourceAnimationIndex),
		    .targetSkeletonAssetId = skeleton.assetId,
		    .durationSeconds = importedClip.durationSeconds,
		    .animation = PrepareAnimation(importedClip, skeleton)};
	}

	void Build(const ImportedScene& importedScene, std::string_view sceneAssetId, CookedSceneBuild& outBuild)
	{
		outBuild.outputs.animationAssets.reserve(importedScene.animations.size());
		outBuild.manifest.animationReferences.reserve(importedScene.animations.size());

		std::unordered_set<std::uint32_t> sourceAnimationIndices;
		for (std::size_t clipIndex = 0; clipIndex < importedScene.animations.size(); ++clipIndex)
		{
			const ImportedAnimationClip& importedClip = importedScene.animations[clipIndex];
			if (!sourceAnimationIndices.insert(importedClip.sourceAnimationIndex).second)
			{
				throw Diagnostics::Error(std::format("Imported animation clip {} duplicates a source animation index.", clipIndex));
			}

			CookedAnimationAssetBuild animationAsset = BuildAsset(sceneAssetId, importedClip, clipIndex, outBuild);

			outBuild.manifest.animationReferences.push_back({.animationAssetId = animationAsset.assetId, .sourceInstanceId = outBuild.sourceInstanceId});
			outBuild.outputs.animationAssets.push_back(std::move(animationAsset));
		}
	}
}
