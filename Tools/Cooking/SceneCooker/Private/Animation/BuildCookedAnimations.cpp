// Builds the runtime animations of one imported scene.

#include "SceneCookStages.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/FnvHash.h"

#include <ozz/animation/offline/animation_builder.h>
#include <ozz/animation/runtime/skeleton_utils.h>

#include <format>
#include <utility>

static void FillRestPoseTracks(const ozz::animation::Skeleton& skeleton, ozz::animation::offline::RawAnimation& raw)
{
	for (int joint = 0; joint < skeleton.num_joints(); ++joint)
	{
		const auto rest = ozz::animation::GetJointRestPoseLocalSpace(skeleton, joint);
		auto& track = raw.tracks[joint];

		const bool bTranslationsEmpty = track.translations.empty();
		if (bTranslationsEmpty)
		{
			track.translations.push_back({0.0f, rest.translation});
		}

		const bool bRotationsEmpty = track.rotations.empty();
		if (bRotationsEmpty)
		{
			track.rotations.push_back({0.0f, rest.rotation});
		}

		const bool bScalesEmpty = track.scales.empty();
		if (bScalesEmpty)
		{
			track.scales.push_back({0.0f, rest.scale});
		}
	}
}

static ozz::animation::Animation PrepareAnimation(const ImportedAnimationClip& clip, const CookedSkeletonAssetBuild& skeleton)
{
	ozz::animation::offline::RawAnimation raw;
	auto* const nameData = clip.Name.data();
	const auto nameLength = clip.Name.size();
	raw.name.assign(nameData, nameLength);
	raw.duration = clip.DurationSeconds > 0.0f ? clip.DurationSeconds : 1.0f;

	const auto jointCount = skeleton.Evaluation.num_joints();
	raw.tracks.resize(jointCount);

	std::size_t keyCount = 0;
	for (const auto& channel : clip.Channels)
	{
		const auto& joint = skeleton.Joints[channel.TargetJointIndex];
		auto& track = raw.tracks[joint.EvaluationJointIndex];
		keyCount += BakeAnimationPreviewTrack(channel, clip.DurationSeconds, track);
		const bool bKeyCountAboveLimit = keyCount > Assets::kMaxAnimationKeys;
		if (bKeyCountAboveLimit)
		{
			throw Diagnostics::Error("Animation preview exceeds the supported key capacity.");
		}
	}

	FillRestPoseTracks(skeleton.Evaluation, raw);

	ozz::animation::offline::AnimationBuilder builder;
	auto animation = builder(raw);
	const bool bHasAnimation = static_cast<bool>(animation);
	if (!bHasAnimation)
	{
		throw Diagnostics::Error("Could not prepare the animation preview.");
	}

	return std::move(*animation);
}

static CookedAnimationAssetBuild BuildAsset(std::string_view sourceId, const ImportedAnimationClip& importedClip, const CookedSceneBuild& build)
{
	const bool bValidName = importedClip.Name.size() < 64 && importedClip.Name.find('\0') == std::string::npos;
	if (!bValidName)
	{
		const std::string message = std::format("Imported animation clip {} exceeds the cooked name limit.", importedClip.SourceAnimationIndex);
		throw Diagnostics::Error(message);
	}

	const auto& skeleton = build.SkeletonAssets[importedClip.TargetSkeletonIndex];
	const auto animationIdentity = std::format("{}#animation#{}", sourceId, importedClip.SourceAnimationIndex);
	CookedAnimationAssetBuild asset = {
		.AssetId = Hash::Fnv1a64(animationIdentity),
		.TargetSkeletonAssetId = skeleton.AssetId,
		.DurationSeconds = importedClip.DurationSeconds,
		.Animation = PrepareAnimation(importedClip, skeleton)};
	return asset;
}

void BuildCookedAnimations(const ImportedScene& importedScene, std::string_view sourceId, CookedSceneBuild& outBuild)
{
	const bool bHasAnimation = static_cast<bool>(importedScene.Animation);
	if (bHasAnimation)
	{
		auto animationAsset = BuildAsset(sourceId, *importedScene.Animation, outBuild);
		const auto& asset = outBuild.AnimationAssets.emplace_back(std::move(animationAsset));
		outBuild.Scene.AnimationReferences.push_back({.AnimationAssetId = asset.AssetId, .SourceInstanceId = outBuild.SourceInstanceId});
	}
}
