#include "Assets/Public/Cooked/CookedSceneManifest.h"

#include "Skeletons/CookedSceneSkeletonBuilder.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/HashUtils.h"

#include <ozz/animation/offline/raw_skeleton.h>
#include <ozz/animation/offline/skeleton_builder.h>

#include <algorithm>
#include <format>
#include <string>
#include <utility>

namespace CookedSceneSkeletonBuilder
{
	static Assets::CookedAssetId BuildSkeletonAssetId(std::string_view sceneAssetId, std::uint32_t sourceSkinIndex)
	{
		return Hash::Fnv1a64(std::string(sceneAssetId) + "#skeleton#" + std::to_string(sourceSkinIndex));
	}

	static ozz::animation::offline::RawSkeleton::Joint& AppendEvaluationJoint(
		ozz::animation::offline::RawSkeleton::Joint::Children& siblings,
		const ImportedBindTransform& local,
		std::uint32_t& jointCount)
	{
		if (jointCount == Assets::kMaxAnimationEvaluationJoints)
		{
			throw Diagnostics::Error("Animation preview exceeds 1,024 evaluation joints including parent helpers; simplify the exported rig.");
		}
		++jointCount;
		auto& joint = siblings.emplace_back();
		joint.transform = {
			{local.translation.x, local.translation.y, local.translation.z},
			{local.rotation.x, local.rotation.y, local.rotation.z, local.rotation.w},
			{local.scale.x, local.scale.y, local.scale.z}
		};
		return joint;
	}

	static void AppendEvaluationBranch(
		const ImportedSkeleton& skeleton,
		std::uint32_t jointIndex,
		ozz::animation::offline::RawSkeleton::Joint::Children& siblings,
		std::uint32_t& jointCount,
		CookedSkeletonAssetBuild& asset)
	{
		const auto& joint = skeleton.joints[jointIndex];
		auto* evaluationSiblings = &siblings;
		if (joint.parentSpace)
		{
			evaluationSiblings = &AppendEvaluationJoint(siblings, *joint.parentSpace, jointCount).children;
		}
		asset.joints[jointIndex].evaluationJointIndex = jointCount;
		auto& evaluationJoint = AppendEvaluationJoint(*evaluationSiblings, joint.bindLocal, jointCount);
		evaluationJoint.name.assign(joint.name.data(), joint.name.size());
		for (std::uint32_t child = 0; child < skeleton.joints.size(); ++child)
		{
			if (skeleton.joints[child].parentJointIndex == jointIndex)
			{
				AppendEvaluationBranch(skeleton, child, evaluationJoint.children, jointCount, asset);
			}
		}
	}

	static void PrepareEvaluationSkeleton(const ImportedSkeleton& importedSkeleton, CookedSkeletonAssetBuild& asset)
	{
		ozz::animation::offline::RawSkeleton raw;
		std::uint32_t jointCount = 0;
		for (std::uint32_t joint = 0; joint < importedSkeleton.joints.size(); ++joint)
		{
			if (importedSkeleton.joints[joint].parentJointIndex == Assets::kInvalidCookedSkeletonJointIndex)
			{
				AppendEvaluationBranch(importedSkeleton, joint, raw.roots, jointCount, asset);
			}
		}
		// With in-range parents, any joint unreachable from a root belongs to a cyclic branch.
		const bool bCyclicHierarchy = std::ranges::any_of(asset.joints, [](const auto& joint) { return joint.evaluationJointIndex == Assets::kInvalidCookedSkeletonJointIndex; });
		if (bCyclicHierarchy)
		{
			throw Diagnostics::Error(std::format("Imported skin {} has a cyclic joint hierarchy.", importedSkeleton.sourceSkinIndex));
		}

		ozz::animation::offline::SkeletonBuilder builder;
		auto skeleton = builder(raw);
		if (!skeleton)
		{
			throw Diagnostics::Error("Could not prepare the animation-preview skeleton.");
		}
		asset.evaluation = std::move(*skeleton);
	}

	void BuildSkeletons(const ImportedScene& importedScene, std::string_view sceneAssetId, CookedSceneBuild& outBuild)
	{
		outBuild.outputs.skeletonAssets.reserve(importedScene.skeletons.size());
		outBuild.manifest.skeletonRefs.reserve(importedScene.skeletons.size());

		for (const ImportedSkeleton& importedSkeleton : importedScene.skeletons)
		{
			CookedSkeletonAssetBuild skeletonAsset;
			skeletonAsset.assetId = BuildSkeletonAssetId(sceneAssetId, importedSkeleton.sourceSkinIndex);
			skeletonAsset.joints.reserve(importedSkeleton.joints.size());
			for (const ImportedJoint& joint : importedSkeleton.joints)
			{
				skeletonAsset.joints.push_back({.sourceNodeIndex = joint.sourceNodeIndex, .inverseBindMatrix = joint.inverseBindMatrix});
			}
			PrepareEvaluationSkeleton(importedSkeleton, skeletonAsset);

			outBuild.manifest.skeletonRefs.push_back(skeletonAsset.assetId);
			outBuild.outputs.skeletonAssets.push_back(std::move(skeletonAsset));
		}
	}
}
