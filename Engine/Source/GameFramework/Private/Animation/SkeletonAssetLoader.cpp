// Loads a skeleton asset into its playable form, rejecting data the animation runtime could not safely accept.

#include "PCH.h"
#include "Animation/SkeletonAssetLoader.h"

#include "Animation/OzzArchiveInput.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Assets/Public/Scene/Animation/SkeletonTransformContract.h"
#include "Core/Public/Diagnostics/Error.h"

#include <ozz/animation/runtime/skeleton_utils.h>
#include <ozz/base/io/archive.h>
#include <ozz/base/maths/soa_transform.h>
#include <ozz/base/maths/transform.h>

#include <algorithm>
#include <array>
#include <utility>

static constexpr std::uint32_t kOzzSkeletonSchema = 2;

static_assert(ozz::io::internal::Version<const ozz::animation::Skeleton>::kValue == kOzzSkeletonSchema, "Update cooked Ozz archive admission for the SDK schema.");

static void ValidateSkeletonArchiveSize(std::span<const std::uint8_t> archive, std::size_t skinJointCount, Assets::AssetLoadBudget& budget)
{
	using Tag = ozz::io::internal::Tag<const ozz::animation::Skeleton>;
	Files::BinarySpanReader reader(archive);
	RequireOzzArchiveHeader(reader, {Tag::Get(), Tag::kTagLength}, kOzzSkeletonSchema);
	const auto jointCount = reader.Read<std::uint32_t>();
	const auto nameBytes = reader.Read<std::uint32_t>();
	const bool bJointCountSupported = jointCount >= skinJointCount && jointCount <= Assets::kMaxAnimationEvaluationJoints;
	const bool bNamesFit = bJointCountSupported && nameBytes <= jointCount * 64;
	if (!bNamesFit)
	{
		throw Diagnostics::Error("Cooked Ozz skeleton has invalid joint or name capacity.");
	}

	auto names = reader.ReadBytes(nameBytes);
	for (std::uint32_t joint = 0; joint < jointCount; ++joint)
	{
		const auto end = std::find(names.begin(), names.end(), 0);
		if (end == names.end() || end - names.begin() >= 64)
		{
			throw Diagnostics::Error("Cooked Ozz skeleton has an invalid joint name.");
		}
		names = names.subspan(end - names.begin() + 1);
	}

	const auto soaCount = (jointCount + 3) / 4;
	constexpr std::size_t kArchiveFloatsPerSoaTransform = 40;
	const auto poseBytes = soaCount * kArchiveFloatsPerSoaTransform * sizeof(float);
	const auto parentBytes = jointCount * sizeof(std::int16_t);
	if (!names.empty() || reader.GetRemainingByteCount() != parentBytes + poseBytes)
	{
		throw Diagnostics::Error("Cooked Ozz skeleton archive size does not match its joints.");
	}
	budget.Reserve(nameBytes + parentBytes);
	budget.Reserve(jointCount, sizeof(const char*));
	budget.Reserve(soaCount, sizeof(ozz::math::SoaTransform));
}

static void ValidateEvaluationJoints(const ozz::animation::Skeleton& skeleton)
{
	std::array<int, Assets::kMaxAnimationEvaluationJoints> ancestors;
	std::size_t depth = 0;
	for (int index = 0; index < skeleton.num_joints(); ++index)
	{
		const auto parent = skeleton.joint_parents()[index];
		if (parent == ozz::animation::Skeleton::kNoParent)
		{
			depth = 0;
		}
		else
		{
			while (depth > 0 && ancestors[depth - 1] != parent)
			{
				--depth;
			}
			if (depth == 0)
			{
				throw Diagnostics::Error("Cooked Ozz skeleton must use depth-first parent-before-child evaluation order.");
			}
		}
		ancestors[depth++] = index;

		const auto rest = ozz::animation::GetJointRestPoseLocalSpace(skeleton, index);
		const float components[] = {rest.translation.x, rest.translation.y, rest.translation.z, rest.scale.x, rest.scale.y, rest.scale.z};
		for (float component : components)
		{
			if (!(std::abs(component) <= 65504.0f))
			{
				throw Diagnostics::Error("Cooked Ozz skeleton contains invalid evaluation transforms.");
			}
		}
		const float lengthSquared = ozz::math::Dot(rest.rotation, rest.rotation);
		if (!(std::abs(lengthSquared - 1.0f) <= 1.0e-3f))
		{
			throw Diagnostics::Error("Cooked Ozz skeleton contains an invalid evaluation rotation.");
		}
	}
}

static void ValidateSkinJoints(const SkeletonResource& skeleton)
{
	const auto joints = std::span(skeleton.joints);
	std::array<bool, Assets::kMaxAnimationEvaluationJoints> mapped{};
	for (std::size_t index = 0; index < joints.size(); ++index)
	{
		const auto& joint = joints[index];
		const bool bValidNode = joint.sourceNodeIndex != Assets::kInvalidSkeletonJointIndex;
		const bool bValidMapping = joint.evaluationJointIndex < static_cast<std::uint32_t>(skeleton.evaluation.num_joints());
		if (!bValidNode || !bValidMapping)
		{
			throw Diagnostics::Error("Cooked skeleton has invalid skin identity or evaluation mapping");
		}
		if (std::exchange(mapped[joint.evaluationJointIndex], true))
		{
			throw Diagnostics::Error("Cooked skeleton maps multiple skin joints to one evaluation joint");
		}
		const auto previous = joints.first(index);
		if (std::ranges::find(previous, joint.sourceNodeIndex, &Assets::SkeletonJoint::sourceNodeIndex) != previous.end())
		{
			throw Diagnostics::Error("Cooked skeleton repeats a source node identity");
		}
		const bool bInvertible = SkeletonTransformContract::IsFiniteAndInvertible(joint.inverseBindMatrix);
		if (!bInvertible)
		{
			throw Diagnostics::Error("Cooked skeleton contains an invalid inverse bind matrix");
		}
	}
}

SkeletonResource LoadSkeleton(std::span<const std::uint8_t> bytes, Assets::AssetId assetId, Assets::AssetLoadBudget& budget)
{
	auto asset = Assets::ReadSkeleton(bytes, budget);
	ValidateSkeletonArchiveSize(asset.ozzArchive, asset.joints.size(), budget);

	SkeletonResource skeleton{.assetId = assetId, .joints = std::move(asset.joints)};
	OzzArchiveInput input(asset.ozzArchive);
	ozz::io::IArchive archive(&input);
	archive >> skeleton.evaluation;
	ValidateEvaluationJoints(skeleton.evaluation);
	ValidateSkinJoints(skeleton);
	return skeleton;
}
