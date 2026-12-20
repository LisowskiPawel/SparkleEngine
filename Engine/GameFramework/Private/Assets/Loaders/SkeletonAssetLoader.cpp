#include "PCH.h"

#include "Assets/Loaders/SkeletonAssetLoader.h"
#include "Assets/Loaders/OzzArchiveInput.h"
#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Animation/SkeletonResource.h"
#include "Assets/Public/Cooked/CookedSkeletonAsset.h"
#include "Assets/Public/Scene/Animations/SkeletonTransformContract.h"

#include <ozz/animation/runtime/skeleton_utils.h>
#include <ozz/base/maths/soa_transform.h>
#include <ozz/base/maths/transform.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace Assets
{
	static void ValidateSkeletonArchiveSize(Files::BinarySpanReader& reader, std::uint32_t skinJointCount, CookedAssetAllocationBudget& budget)
	{
		CheckOzzArchiveHeader<ozz::animation::Skeleton, 2>(reader);
		const auto jointCount = reader.Read<std::uint32_t>();
		const auto nameBytes = reader.Read<std::uint32_t>();
		const bool bJointCountSupported = jointCount >= skinJointCount && jointCount <= kMaxAnimationEvaluationJoints;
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
		budget.ReserveArray<const char*>(jointCount);
		budget.ReserveArray<ozz::math::SoaTransform>(soaCount);
	}

	static void ValidateEvaluationJoints(const ozz::animation::Skeleton& skeleton)
	{
		std::array<int, kMaxAnimationEvaluationJoints> ancestors;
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
				if (!std::isfinite(component) || std::abs(component) > 65504.0f)
				{
					throw Diagnostics::Error("Cooked Ozz skeleton contains invalid evaluation transforms.");
				}
			}
			const float lengthSquared = ozz::math::Dot(rest.rotation, rest.rotation);
			if (!std::isfinite(lengthSquared) || std::abs(lengthSquared - 1.0f) > 1.0e-3f)
			{
				throw Diagnostics::Error("Cooked Ozz skeleton contains an invalid evaluation rotation.");
			}
		}
	}

	static void ValidateSkinJoints(const SkeletonResource& skeleton)
	{
		const auto joints = std::span(skeleton.joints);
		std::array<bool, kMaxAnimationEvaluationJoints> mapped{};
		for (std::size_t index = 0; index < joints.size(); ++index)
		{
			const auto& joint = joints[index];
			const bool bValidNode = joint.sourceNodeIndex != kInvalidCookedSkeletonJointIndex;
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
			if (std::ranges::find(previous, joint.sourceNodeIndex, &CookedSkeletonJointRecord::sourceNodeIndex) != previous.end())
			{
				throw Diagnostics::Error("Cooked skeleton repeats a source node identity");
			}
			const bool bFinite = SkeletonTransformContract::IsFinite(joint.inverseBindMatrix);
			const bool bInvertible = bFinite && SkeletonTransformContract::IsInvertible(joint.inverseBindMatrix);
			if (!bInvertible)
			{
				throw Diagnostics::Error("Cooked skeleton contains an invalid inverse bind matrix");
			}
		}
	}

	SkeletonResource SkeletonAssetLoader::Load(std::span<const std::uint8_t> bytes, CookedAssetId skeletonAssetId, CookedAssetAllocationBudget& budget)
	{
		Files::BinarySpanReader reader(bytes);
		const auto header = reader.Read<CookedSkeletonAssetHeader>();
		const bool bValidJointCount = header.jointCount != 0 && header.jointCount <= kMaxAnimationEvaluationJoints;
		if (!header.fileHeader.HasMagic(kCookedSkeletonAssetMagic) || !bValidJointCount)
		{
			throw Diagnostics::Error("Invalid cooked skeleton header or joint capacity; recook the asset.");
		}
		SkeletonResource skeleton;
		skeleton.assetId = skeletonAssetId;
		budget.ReserveArray<CookedSkeletonJointRecord>(header.jointCount);
		skeleton.joints = reader.ReadArray<CookedSkeletonJointRecord>(header.jointCount);
		const auto archiveBytes = reader.ReadBytes(reader.GetRemainingByteCount());
		Files::BinarySpanReader preflight(archiveBytes);
		ValidateSkeletonArchiveSize(preflight, header.jointCount, budget);

		OzzArchiveInput input(archiveBytes);
		ozz::io::IArchive archive(&input);
		archive >> skeleton.evaluation;
		ValidateEvaluationJoints(skeleton.evaluation);
		ValidateSkinJoints(skeleton);
		return skeleton;
	}
}
