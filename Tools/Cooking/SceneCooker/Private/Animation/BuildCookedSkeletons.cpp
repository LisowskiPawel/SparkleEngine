// Builds the runtime skeletons of one imported scene.

#include "SceneCookStages.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/FnvHash.h"

#include <ozz/animation/offline/raw_skeleton.h>
#include <ozz/animation/offline/skeleton_builder.h>

#include <algorithm>
#include <format>
#include <utility>

static ozz::animation::offline::RawSkeleton::Joint& AppendEvaluationJoint(
	ozz::animation::offline::RawSkeleton::Joint::Children& siblings,
	const ImportedBindTransform& local,
	std::uint32_t& jointCount)
{
	const bool bIsMaxAnimationEvaluationJoints = jointCount == Assets::kMaxAnimationEvaluationJoints;
	if (bIsMaxAnimationEvaluationJoints)
	{
		throw Diagnostics::Error("Animation preview exceeds 1,024 evaluation joints including parent helpers; simplify the exported rig.");
	}

	++jointCount;
	auto& joint = siblings.emplace_back();
	joint.transform = {
		{local.Translation.x, local.Translation.y, local.Translation.z},
		{local.Rotation.x, local.Rotation.y, local.Rotation.z, local.Rotation.w},
		{local.Scale.x, local.Scale.y, local.Scale.z}};
	return joint;
}

static void AppendEvaluationBranch(
	const ImportedSkeleton& skeleton,
	std::uint32_t jointIndex,
	ozz::animation::offline::RawSkeleton::Joint::Children& siblings,
	std::uint32_t& jointCount,
	CookedSkeletonAssetBuild& asset)
{
	const auto& joint = skeleton.Joints[jointIndex];
	auto* evaluationSiblings = &siblings;
	const bool bHasParentSpace = static_cast<bool>(joint.ParentSpace);
	if (bHasParentSpace)
	{
		evaluationSiblings = &AppendEvaluationJoint(siblings, *joint.ParentSpace, jointCount).children;
	}

	asset.Joints[jointIndex].EvaluationJointIndex = jointCount;
	auto& evaluationJoint = AppendEvaluationJoint(*evaluationSiblings, joint.BindLocal, jointCount);
	auto* const nameData = joint.Name.data();
	const auto nameLength = joint.Name.size();
	evaluationJoint.name.assign(nameData, nameLength);

	for (std::uint32_t child = 0; child < skeleton.Joints.size(); ++child)
	{
		const bool bParentJointIndexMatches = skeleton.Joints[child].ParentJointIndex == jointIndex;
		if (bParentJointIndexMatches)
		{
			AppendEvaluationBranch(skeleton, child, evaluationJoint.children, jointCount, asset);
		}
	}
}

static void PrepareEvaluationSkeleton(const ImportedSkeleton& importedSkeleton, CookedSkeletonAssetBuild& asset)
{
	ozz::animation::offline::RawSkeleton raw;
	std::uint32_t jointCount = 0;
	for (std::uint32_t joint = 0; joint < importedSkeleton.Joints.size(); ++joint)
	{
		const bool bIsInvalidSkeletonJointIndex = importedSkeleton.Joints[joint].ParentJointIndex == Assets::kInvalidSkeletonJointIndex;
		if (bIsInvalidSkeletonJointIndex)
		{
			AppendEvaluationBranch(importedSkeleton, joint, raw.roots, jointCount, asset);
		}
	}

	// With in-range parents, any joint unreachable from a root belongs to a cyclic branch.
	const bool bCyclicHierarchy = std::ranges::any_of(
		asset.Joints,
		[](const auto& joint)
		{
			const bool bMatches = joint.EvaluationJointIndex == Assets::kInvalidSkeletonJointIndex;
			return bMatches;
		});
	if (bCyclicHierarchy)
	{
		const std::string message = std::format("Imported skin {} has a cyclic joint hierarchy.", importedSkeleton.SourceSkinIndex);
		throw Diagnostics::Error(message);
	}

	ozz::animation::offline::SkeletonBuilder builder;
	auto skeleton = builder(raw);
	const bool bHasSkeleton = static_cast<bool>(skeleton);
	if (!bHasSkeleton)
	{
		throw Diagnostics::Error("Could not prepare the animation-preview skeleton.");
	}

	asset.Evaluation = std::move(*skeleton);
}

void BuildCookedSkeletons(const ImportedScene& importedScene, std::string_view sourceId, CookedSceneBuild& outBuild)
{
	for (const ImportedSkeleton& importedSkeleton : importedScene.Skeletons)
	{
		auto& skeletonAsset = outBuild.SkeletonAssets.emplace_back();
		const auto skeletonIdentity = std::format("{}#skeleton#{}", sourceId, importedSkeleton.SourceSkinIndex);
		skeletonAsset.AssetId = Hash::Fnv1a64(skeletonIdentity);

		for (const ImportedJoint& joint : importedSkeleton.Joints)
		{
			skeletonAsset.Joints.push_back({.SourceNodeIndex = joint.SourceNodeIndex, .InverseBindMatrix = joint.InverseBindMatrix});
		}

		PrepareEvaluationSkeleton(importedSkeleton, skeletonAsset);
		outBuild.Scene.SkeletonRefs.push_back(skeletonAsset.AssetId);
	}
}
