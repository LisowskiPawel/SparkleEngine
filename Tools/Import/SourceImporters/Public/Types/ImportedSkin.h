#pragma once

#include "Core/Public/Math/MathUtils.h"

#include <DirectXMath.h>

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

using ImportedSkeletonIndex = std::uint32_t;

inline constexpr ImportedSkeletonIndex kInvalidImportedSkeletonIndex = (std::numeric_limits<ImportedSkeletonIndex>::max)();

struct ImportedBindTransform
{
	DirectX::XMFLOAT3 translation;
	DirectX::XMFLOAT4 rotation;
	DirectX::XMFLOAT3 scale;
};

struct ImportedJoint
{
	std::string name;
	std::uint32_t sourceNodeIndex = (std::numeric_limits<std::uint32_t>::max)();
	std::uint32_t parentJointIndex = (std::numeric_limits<std::uint32_t>::max)();
	DirectX::XMFLOAT4X4 inverseBindMatrix = MathUtils::IdentityFloat4x4();
	ImportedBindTransform bindLocal;
	std::optional<ImportedBindTransform> parentSpace;
};

struct ImportedSkeleton
{
	std::uint32_t sourceSkinIndex = 0;
	DirectX::XMFLOAT4X4 skinReferenceToWorld = MathUtils::IdentityFloat4x4();
	std::vector<ImportedJoint> joints;
};
