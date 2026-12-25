// Describes how one skin joint binds a mesh to an evaluated skeleton.

#pragma once

#include <DirectXMath.h>

#include <cstdint>
#include <limits>

namespace Assets
{
	inline constexpr std::uint32_t kInvalidSkeletonJointIndex = (std::numeric_limits<std::uint32_t>::max)();
	inline constexpr std::uint32_t kMaxAnimationEvaluationJoints = 1024;
	inline constexpr std::uint32_t kMaxAnimationKeys = 4000000;

	struct SkeletonJoint
	{
		std::uint32_t sourceNodeIndex = (std::numeric_limits<std::uint32_t>::max)();
		std::uint32_t evaluationJointIndex = kInvalidSkeletonJointIndex;
		DirectX::XMFLOAT4X4 inverseBindMatrix;
	};
}
