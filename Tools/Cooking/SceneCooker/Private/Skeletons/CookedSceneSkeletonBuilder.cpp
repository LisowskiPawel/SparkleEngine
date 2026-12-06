#include "PCH.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneMetadataRecords.h"

#include "Skeletons/CookedSceneSkeletonBuilder.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/HashUtils.h"
#include "GameFramework/Public/Scene/Animations/SkeletonTransformContract.h"

#include <ozz/animation/offline/raw_skeleton.h>
#include <ozz/animation/offline/skeleton_builder.h>

#include <algorithm>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <format>
#include <limits>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace CookedSceneSkeletonBuilder
{
	static Assets::CookedAssetId BuildSkeletonAssetId(std::string_view sceneAssetId, std::uint32_t sourceSkinIndex)
	{
		return Hash::Fnv1a64(std::string(sceneAssetId) + "#skeleton#" + std::to_string(sourceSkinIndex));
	}

	static ozz::math::Transform BuildLocalTransform(const DirectX::XMFLOAT4X4& matrix)
	{
		DirectX::XMVECTOR scale;
		DirectX::XMVECTOR rotation;
		DirectX::XMVECTOR translation;
		const auto transform = DirectX::XMLoadFloat4x4(&matrix);
		const bool bDecomposed = DirectX::XMMatrixDecompose(&scale, &rotation, &translation, transform);
		const bool bValidRotation = bDecomposed && DirectX::XMVectorGetX(DirectX::XMVector4LengthSq(rotation)) > 1.0e-8f;
		if (!bValidRotation)
		{
			throw Diagnostics::Error("Animation preview cannot decompose a bind transform; bake the source rig.");
		}
		DirectX::XMFLOAT3 localTranslation, localScale;
		DirectX::XMFLOAT4 localRotation;
		const auto normalizedRotation = DirectX::XMQuaternionNormalize(rotation);
		DirectX::XMStoreFloat3(&localTranslation, translation);
		DirectX::XMStoreFloat4(&localRotation, normalizedRotation);
		DirectX::XMStoreFloat3(&localScale, scale);
		const auto reconstructed = DirectX::XMMatrixAffineTransformation(scale, DirectX::XMVectorZero(), normalizedRotation, translation);
		DirectX::XMFLOAT4X4 reconstructedValues;
		DirectX::XMStoreFloat4x4(&reconstructedValues, reconstructed);
		for (std::uint32_t row = 0; row < 4; ++row)
		{
			for (std::uint32_t column = 0; column < 4; ++column)
			{
				const float expected = matrix.m[row][column];
				const float error = std::abs(reconstructedValues.m[row][column] - expected);
				if (error > 1.0e-5f + 1.0e-5f * std::abs(expected))
				{
					throw Diagnostics::Error("Animation preview would lose shear or non-TRS bind data; bake the source transforms before export.");
				}
			}
		}
		const float components[] = {localTranslation.x, localTranslation.y, localTranslation.z, localScale.x, localScale.y, localScale.z};
		for (float component : components)
		{
			if (!std::isfinite(component) || std::abs(component) > 65504.0f)
			{
				throw Diagnostics::Error("Animation preview bind transform exceeds the skeletal numeric range; rescale the source rig.");
			}
		}
		return {{localTranslation.x, localTranslation.y, localTranslation.z}, {localRotation.x, localRotation.y, localRotation.z, localRotation.w}, {localScale.x, localScale.y, localScale.z}};
	}

	static ozz::animation::offline::RawSkeleton::Joint& AppendEvaluationJoint(
	    ozz::animation::offline::RawSkeleton::Joint::Children& siblings,
	    const DirectX::XMFLOAT4X4& transform,
	    std::uint32_t& jointCount)
	{
		if (jointCount == Assets::kMaxAnimationEvaluationJoints)
		{
			throw Diagnostics::Error("Animation preview exceeds 1,024 evaluation joints including parent helpers; simplify the exported rig.");
		}
		++jointCount;
		auto& joint = siblings.emplace_back();
		joint.transform = BuildLocalTransform(transform);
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
		const DirectX::XMFLOAT4X4 identity{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
		auto* evaluationSiblings = &siblings;
		if (std::memcmp(&joint.parentSpaceTransform, &identity, sizeof(identity)) != 0)
		{
			evaluationSiblings = &AppendEvaluationJoint(siblings, joint.parentSpaceTransform, jointCount).children;
		}
		asset.joints[jointIndex].evaluationJointIndex = jointCount;
		auto& evaluationJoint = AppendEvaluationJoint(*evaluationSiblings, joint.bindLocalTransform, jointCount);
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

		std::unordered_set<std::uint32_t> sourceSkinIndices;
		for (std::size_t skeletonIndex = 0; skeletonIndex < importedScene.skeletons.size(); ++skeletonIndex)
		{
			const ImportedSkeleton& importedSkeleton = importedScene.skeletons[skeletonIndex];
			if (importedSkeleton.joints.size() > Assets::kMaxAnimationEvaluationJoints)
			{
				throw Diagnostics::Error("Animation preview exceeds 1,024 joints before parent helper expansion; simplify the exported rig.");
			}
			if (!importedSkeleton.IsValid())
			{
				throw Diagnostics::Error(std::format("Imported skeleton {} has no joints.", skeletonIndex));
			}
			if (!sourceSkinIndices.insert(importedSkeleton.sourceSkinIndex).second)
			{
				throw Diagnostics::Error(std::format("Imported skeleton {} duplicates source skin index {}.", skeletonIndex, importedSkeleton.sourceSkinIndex));
			}

			CookedSkeletonAssetBuild skeletonAsset;
			skeletonAsset.assetId = BuildSkeletonAssetId(sceneAssetId, importedSkeleton.sourceSkinIndex);
			skeletonAsset.joints.reserve(importedSkeleton.joints.size());

			std::unordered_set<std::uint32_t> sourceNodeIndices;
			for (std::size_t jointIndex = 0; jointIndex < importedSkeleton.joints.size(); ++jointIndex)
			{
				const ImportedJoint& importedJoint = importedSkeleton.joints[jointIndex];

				const bool bJointNameValid = importedJoint.name.size() < 64 && importedJoint.name.find('\0') == std::string::npos;
				const bool bJointIdentityValid = bJointNameValid && importedJoint.sourceNodeIndex != (std::numeric_limits<std::uint32_t>::max)();

				const bool bSourceNodeUnique = bJointIdentityValid && sourceNodeIndices.insert(importedJoint.sourceNodeIndex).second;
				const bool bRootJoint = importedJoint.parentJointIndex == (std::numeric_limits<std::uint32_t>::max)();
				const bool bParentValid = bRootJoint || importedJoint.parentJointIndex < importedSkeleton.joints.size();
				const bool bJointValid = bSourceNodeUnique && bParentValid;

				if (!bJointValid)
				{
					throw Diagnostics::Error(std::format("Imported skeleton {} has invalid joint {}.", skeletonIndex, jointIndex));
				}

				const auto* parentBindModel = bRootJoint ? nullptr : &importedSkeleton.joints[importedJoint.parentJointIndex].bindModelTransform;

				const bool bInverseBindFinite = SkeletonTransformContract::IsFinite(importedJoint.inverseBindMatrix);
				const bool bLocalBindFinite = bInverseBindFinite && SkeletonTransformContract::IsFinite(importedJoint.bindLocalTransform);
				const bool bParentSpaceFinite = bLocalBindFinite && SkeletonTransformContract::IsFinite(importedJoint.parentSpaceTransform);
				const bool bModelBindFinite = bParentSpaceFinite && SkeletonTransformContract::IsFinite(importedJoint.bindModelTransform);
				const bool bInverseBindInvertible = bModelBindFinite && SkeletonTransformContract::IsInvertible(importedJoint.inverseBindMatrix);
				const bool bLocalBindInvertible = bInverseBindInvertible && SkeletonTransformContract::IsInvertible(importedJoint.bindLocalTransform);
				const bool bBindInvariantSatisfied = bLocalBindInvertible
				    && SkeletonTransformContract::SatisfiesBindInvariant(importedJoint.bindLocalTransform, importedJoint.parentSpaceTransform, parentBindModel, importedJoint.bindModelTransform);

				if (!bBindInvariantSatisfied)
				{
					throw Diagnostics::Error(std::format("Imported skeleton {} joint {} violates the canonical transform contract.", skeletonIndex, jointIndex));
				}

				Assets::CookedSkeletonJointRecord jointRecord;
				jointRecord.sourceNodeIndex = importedJoint.sourceNodeIndex;
				jointRecord.inverseBindMatrix = importedJoint.inverseBindMatrix;
				skeletonAsset.joints.push_back(jointRecord);
			}
			PrepareEvaluationSkeleton(importedSkeleton, skeletonAsset);

			outBuild.manifest.skeletonRefs.push_back(skeletonAsset.assetId);
			outBuild.outputs.skeletonAssets.push_back(std::move(skeletonAsset));
		}
	}
}
