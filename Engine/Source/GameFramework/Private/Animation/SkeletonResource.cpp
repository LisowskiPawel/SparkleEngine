// One skeleton ready for animation evaluation and skinning.

#include "Animation/SkeletonResource.h"

#include "Animation/OzzArchive.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Core/Public/Diagnostics/Error.h"

#include <ozz/base/io/archive.h>

#include <algorithm>
#include <utility>

SkeletonResource LoadSkeleton(std::span<const std::uint8_t> bytes, Assets::AssetId assetId)
{
	Assets::SkeletonAsset asset = Assets::ReadSkeleton(bytes);
	ozz::io::MemoryStream stream;
	FillOzzStream(stream, asset.ozzArchive);
	ozz::io::IArchive archive(&stream);

	SkeletonResource skeleton{.assetId = assetId, .joints = std::move(asset.joints)};
	const bool bSkeleton = archive.TestTag<ozz::animation::Skeleton>();
	if (bSkeleton)
	{
		archive >> skeleton.evaluation;
	}

	// Ozz leaves the skeleton empty when the archive is of a version it cannot read.
	const auto evaluationJointCount = static_cast<std::uint32_t>(skeleton.evaluation.num_joints());
	const auto isMapped = [&](const Assets::SkeletonJoint& joint)
	{
		return joint.evaluationJointIndex < evaluationJointCount;
	};
	if (!std::ranges::all_of(skeleton.joints, isMapped))
	{
		throw Diagnostics::Error("The skin joints do not fit the skeleton; recook the asset.");
	}
	return skeleton;
}
